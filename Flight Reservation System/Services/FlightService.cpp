#include "pch.h"
#include "Headers/FlightService.h"
#include "Headers/SeatLayoutService.h"
#include "Headers/Validation.h"

#include <algorithm>

FlightService::FlightService(std::shared_ptr<DatabaseManager> db,
                             std::shared_ptr<IAirportRepository> airports,
                             std::shared_ptr<IAirlineRepository> airlines,
                             std::shared_ptr<IAircraftTypeRepository> aircraft,
                             std::shared_ptr<IFlightRepository> flights,
                             std::shared_ptr<IReservationRepository> reservations,
                             std::shared_ptr<IPricingPolicy> pricing,
                             std::shared_ptr<IClock> clock)
    : m_db(std::move(db)), m_airports(std::move(airports)), m_airlines(std::move(airlines)),
      m_aircraft(std::move(aircraft)), m_flights(std::move(flights)), m_reservations(std::move(reservations)),
      m_pricing(std::move(pricing)), m_clock(std::move(clock))
{
}

Airport FlightService::RequireAirport(const std::string& code)
{
    auto a = m_airports->FindByCode(code);
    if (!a) throw NotFoundError("Unknown airport: " + code);
    return *a;
}

Airline FlightService::RequireAirline(const std::string& code)
{
    auto a = m_airlines->FindByCode(code);
    if (!a) throw NotFoundError("Unknown airline: " + code);
    return *a;
}

AircraftType FlightService::RequireAircraft(const std::string& code)
{
    auto t = m_aircraft->FindByCode(code);
    if (!t) throw NotFoundError("Unknown aircraft type: " + code);
    return *t;
}

bool FlightService::HasDeparted(const Flight& flight, int32_t date) const
{
    int32_t today = m_clock->TodayLocal();
    if (date < today) return true;
    if (date > today) return false;
    return m_clock->MinutesNowLocal() >= flight.departureMinutes;
}

void FlightService::ReleaseExpiredHolds()
{
    DatabaseManager::Transaction tx(*m_db);
    m_reservations->ExpireStaleHolds(m_clock->NowUnix());
    tx.Commit();
}

FlightSummary FlightService::BuildSummary(const Flight& flight, int32_t date)
{
    FlightSummary s;
    s.flightId = flight.id;
    s.flightNumber = flight.flightNumber;
    s.airline = RequireAirline(flight.airlineCode);
    s.from = RequireAirport(flight.fromAirport);
    s.to = RequireAirport(flight.toAirport);
    s.departureDate = date;
    s.departureMinutes = flight.departureMinutes;
    s.durationMinutes = flight.durationMinutes;

    int64_t t = DateUtil::ToDays(date) * TimeUtil::MinutesPerDay + flight.departureMinutes
              - s.from.utcOffsetMinutes + flight.durationMinutes + s.to.utcOffsetMinutes;
    int64_t days = t / TimeUtil::MinutesPerDay;
    int64_t minutes = t % TimeUtil::MinutesPerDay;
    if (minutes < 0) { minutes += TimeUtil::MinutesPerDay; --days; }
    s.arrivalDate = DateUtil::FromDays(days);
    s.arrivalMinutes = static_cast<int>(minutes);

    auto type = RequireAircraft(flight.aircraftType);
    s.aircraftCode = type.code;
    s.aircraftName = type.name;

    if (auto inst = m_flights->FindInstance(flight.id, date))
        s.isCancelled = inst->status == FlightInstanceStatus::Cancelled;
    return s;
}

FlightOffer FlightService::BuildOffer(const Flight& flight, int32_t date)
{
    FlightOffer offer;
    static_cast<FlightSummary&>(offer) = BuildSummary(flight, date);

    auto type = RequireAircraft(flight.aircraftType);
    std::vector<int> taken;
    if (auto inst = m_flights->FindInstance(flight.id, date))
        taken = m_reservations->FindTakenSeats(inst->id);

    auto seats = SeatLayoutService::EnumerateSeats(type);
    std::vector<int> takenPerClass(kSeatClassCount, 0);
    for (int idx : taken)
        if (idx >= 0 && idx < static_cast<int>(seats.size()))
            ++takenPerClass[static_cast<int>(seats[idx].seatClass)];

    for (SeatClass c : SeatLayoutService::SeatClasses(type))
    {
        CabinAvailability cab;
        cab.seatClass = c;
        cab.totalSeats = SeatLayoutService::SeatCount(type, c);
        cab.availableSeats = offer.isCancelled ? 0 : cab.totalSeats - takenPerClass[static_cast<int>(c)];
        cab.fareCents = m_pricing->FareFor(flight, c, date);
        offer.cabins.push_back(cab);
    }
    return offer;
}

std::vector<Airport> FlightService::GetAirports()
{
    auto lock = m_db->Lock();
    return m_airports->GetAll();
}

std::vector<Airport> FlightService::SearchAirports(const std::string& keyword, int limit)
{
    auto k = Validation::Trim(keyword);
    auto lock = m_db->Lock();
    if (k.empty()) return m_airports->GetAll();
    return m_airports->Search(k, limit);
}

std::vector<Airline> FlightService::GetAirlines()
{
    auto lock = m_db->Lock();
    return m_airlines->GetAll();
}

std::vector<Airport> FlightService::GetReachableDestinations(const std::string& fromAirport)
{
    auto from = Validation::ToUpper(Validation::Trim(fromAirport));
    auto lock = m_db->Lock();
    if (!m_airports->FindByCode(from)) return {};
    auto codes = m_flights->FindDestinationCodes(from, m_clock->TodayLocal());
    return m_airports->FindByCodes(codes);
}

std::vector<FlightOffer> FlightService::SearchFlights(const FlightSearchCriteria& input)
{
    FlightSearchCriteria c = input;
    c.fromAirport = Validation::ToUpper(Validation::Trim(c.fromAirport));
    c.toAirport = Validation::ToUpper(Validation::Trim(c.toAirport));
    if (c.airlineCode) c.airlineCode = Validation::ToUpper(Validation::Trim(*c.airlineCode));
    if (c.airlineCode && c.airlineCode->empty()) c.airlineCode.reset();

    if (c.fromAirport.empty() || c.toAirport.empty())
        throw ValidationError("Please choose both an origin and a destination.");
    if (c.fromAirport == c.toAirport)
        throw ValidationError("Origin and destination must be different.");
    if (!DateUtil::IsValid(c.date))
        throw ValidationError("Please choose a valid travel date.");
    if (c.date < m_clock->TodayLocal())
        throw ValidationError("The travel date cannot be in the past.");
    if (c.passengers < 1 || c.passengers > kMaxPassengersPerBooking)
        throw ValidationError("Number of passengers must be between 1 and " +
                              std::to_string(kMaxPassengersPerBooking) + ".");
    if ((c.earliestDeparture && !TimeUtil::IsValidMinutes(*c.earliestDeparture)) ||
        (c.latestDeparture && !TimeUtil::IsValidMinutes(*c.latestDeparture)))
        throw ValidationError("Invalid departure time range.");

    ReleaseExpiredHolds();
    auto lock = m_db->Lock();
    RequireAirport(c.fromAirport);
    RequireAirport(c.toAirport);

    std::vector<FlightOffer> offers;
    for (const auto& f : m_flights->FindByRoute(c.fromAirport, c.toAirport, c.airlineCode))
    {
        if (!f.OperatesOn(c.date) || HasDeparted(f, c.date)) continue;
        if (c.earliestDeparture && f.departureMinutes < *c.earliestDeparture) continue;
        if (c.latestDeparture && f.departureMinutes > *c.latestDeparture) continue;

        auto offer = BuildOffer(f, c.date);
        if (offer.isCancelled) continue;

        bool enoughSeats = false;
        for (const auto& cab : offer.cabins)
        {
            if (c.seatClass && cab.seatClass != *c.seatClass) continue;
            if (cab.availableSeats >= c.passengers) { enoughSeats = true; break; }
        }
        if (enoughSeats) offers.push_back(std::move(offer));
    }
    std::sort(offers.begin(), offers.end(), [](const FlightOffer& a, const FlightOffer& b) {
        return a.departureMinutes != b.departureMinutes ? a.departureMinutes < b.departureMinutes
                                                        : a.flightNumber < b.flightNumber;
    });
    return offers;
}

FlightOffer FlightService::GetFlightOffer(int64_t flightId, int32_t date)
{
    ReleaseExpiredHolds();
    auto lock = m_db->Lock();
    auto f = m_flights->FindById(flightId);
    if (!f || !f->OperatesOn(date)) throw NotFoundError("This flight does not operate on the selected date.");
    return BuildOffer(*f, date);
}

SeatMap FlightService::GetSeatMap(int64_t flightId, int32_t date)
{
    ReleaseExpiredHolds();
    auto lock = m_db->Lock();
    auto f = m_flights->FindById(flightId);
    if (!f || !f->OperatesOn(date)) throw NotFoundError("This flight does not operate on the selected date.");

    auto type = RequireAircraft(f->aircraftType);
    std::vector<int> taken;
    if (auto inst = m_flights->FindInstance(flightId, date))
        taken = m_reservations->FindTakenSeats(inst->id);

    auto map = SeatLayoutService::BuildSeatMap(type, taken);
    map.flightId = flightId;
    map.date = date;
    return map;
}

std::vector<FlightScheduleView> FlightService::GetSchedules(const std::optional<std::string>& fromAirport,
                                                            const std::optional<std::string>& toAirport)
{
    auto lock = m_db->Lock();
    std::map<std::string, AircraftType> types;
    std::vector<FlightScheduleView> out;
    for (const auto& f : m_flights->FindAll(false))
    {
        if (fromAirport && !fromAirport->empty() && f.fromAirport != Validation::ToUpper(*fromAirport)) continue;
        if (toAirport && !toAirport->empty() && f.toAirport != Validation::ToUpper(*toAirport)) continue;

        auto it = types.find(f.aircraftType);
        if (it == types.end()) it = types.emplace(f.aircraftType, RequireAircraft(f.aircraftType)).first;

        FlightScheduleView v;
        v.flight = f;
        v.airline = RequireAirline(f.airlineCode);
        v.from = RequireAirport(f.fromAirport);
        v.to = RequireAirport(f.toAirport);
        v.aircraftName = it->second.name;
        v.totalSeats = SeatLayoutService::TotalSeats(it->second);
        v.daysText = DaysOfWeek::ToString(f.daysOfWeek);
        out.push_back(std::move(v));
    }
    return out;
}

std::vector<FlightOffer> FlightService::GetDepartures(int32_t date, const std::optional<std::string>& fromAirport)
{
    if (!DateUtil::IsValid(date)) throw ValidationError("Please choose a valid date.");
    ReleaseExpiredHolds();
    auto lock = m_db->Lock();
    std::vector<FlightOffer> out;
    auto flights = (fromAirport && !fromAirport->empty())
        ? m_flights->FindDepartingFrom(Validation::ToUpper(*fromAirport))
        : m_flights->FindAll(true);
    for (const auto& f : flights)
        if (f.OperatesOn(date)) out.push_back(BuildOffer(f, date));
    std::sort(out.begin(), out.end(), [](const FlightOffer& a, const FlightOffer& b) {
        return a.departureMinutes < b.departureMinutes;
    });
    return out;
}

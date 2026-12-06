#include "pch.h"
#include "Headers/FlightManagementService.h"
#include "Headers/SeatLayoutService.h"
#include "Headers/Validation.h"

#include <algorithm>
#include <cctype>

FlightManagementService::FlightManagementService(std::shared_ptr<DatabaseManager> db,
                                                 std::shared_ptr<IAirportRepository> airports,
                                                 std::shared_ptr<IAirlineRepository> airlines,
                                                 std::shared_ptr<IAircraftTypeRepository> aircraft,
                                                 std::shared_ptr<IFlightRepository> flights,
                                                 std::shared_ptr<IReservationRepository> reservations,
                                                 std::shared_ptr<BookingService> bookingService,
                                                 std::shared_ptr<UserSession> session,
                                                 std::shared_ptr<IClock> clock)
    : m_db(std::move(db)), m_airports(std::move(airports)), m_airlines(std::move(airlines)),
      m_aircraft(std::move(aircraft)), m_flights(std::move(flights)), m_reservations(std::move(reservations)),
      m_bookingService(std::move(bookingService)), m_session(std::move(session)), m_clock(std::move(clock))
{
}

namespace
{
    Airport NormalizeAirport(const Airport& input)
    {
        Airport a = input;
        a.code = Validation::ToUpper(Validation::Trim(a.code));
        a.name = Validation::Trim(a.name);
        a.city = Validation::Trim(a.city);
        a.country = Validation::Trim(a.country);
        if (a.code.size() != 3 || !Validation::IsAlpha(a.code))
            throw ValidationError("Airport code must be 3 letters (IATA), e.g. YYC.");
        if (a.name.empty() || a.city.empty() || a.country.empty())
            throw ValidationError("Airport name, city and country are required.");
        if (a.utcOffsetMinutes < -12 * 60 || a.utcOffsetMinutes > 14 * 60)
            throw ValidationError("UTC offset must be between -12:00 and +14:00.");
        return a;
    }

    Airline NormalizeAirline(const Airline& input)
    {
        Airline a = input;
        a.code = Validation::ToUpper(Validation::Trim(a.code));
        a.name = Validation::Trim(a.name);
        if (a.code.size() != 2) throw ValidationError("Airline code must be 2 characters (IATA), e.g. WS.");
        for (char c : a.code)
            if (!std::isalnum(static_cast<unsigned char>(c))) throw ValidationError("Airline code must be letters or digits.");
        if (a.name.empty()) throw ValidationError("Airline name is required.");
        return a;
    }

    AircraftType NormalizeAircraft(const AircraftType& input)
    {
        AircraftType t = input;
        t.code = Validation::ToUpper(Validation::Trim(t.code));
        t.name = Validation::Trim(t.name);
        for (auto& c : t.cabins) c.seatLayout = Validation::ToUpper(Validation::Trim(c.seatLayout));
        SeatLayoutService::Validate(t);
        return t;
    }

    bool SameCabins(const AircraftType& a, const AircraftType& b)
    {
        if (a.cabins.size() != b.cabins.size()) return false;
        for (size_t i = 0; i < a.cabins.size(); ++i)
        {
            const auto& x = a.cabins[i];
            const auto& y = b.cabins[i];
            if (x.seatClass != y.seatClass || x.firstRow != y.firstRow || x.lastRow != y.lastRow ||
                x.seatLayout != y.seatLayout)
                return false;
        }
        return true;
    }

    bool PeriodsOverlap(const Flight& a, const Flight& b)
    {
        int32_t aEnd = a.validTo ? *a.validTo : 99991231;
        int32_t bEnd = b.validTo ? *b.validTo : 99991231;
        return a.validFrom <= bEnd && b.validFrom <= aEnd;
    }
}

Airport FlightManagementService::AddAirport(const Airport& airport)
{
    m_session->RequireAdmin();
    auto a = NormalizeAirport(airport);
    DatabaseManager::Transaction tx(*m_db);
    if (m_airports->FindByCode(a.code)) throw ConflictError("Airport " + a.code + " already exists.");
    m_airports->Add(a);
    tx.Commit();
    return a;
}

Airport FlightManagementService::UpdateAirport(const Airport& airport)
{
    m_session->RequireAdmin();
    auto a = NormalizeAirport(airport);
    DatabaseManager::Transaction tx(*m_db);
    if (!m_airports->Update(a)) throw NotFoundError("Airport " + a.code + " not found.");
    tx.Commit();
    return a;
}

void FlightManagementService::RemoveAirport(const std::string& code)
{
    m_session->RequireAdmin();
    auto c = Validation::ToUpper(Validation::Trim(code));
    DatabaseManager::Transaction tx(*m_db);
    if (m_airports->IsInUse(c)) throw ConflictError("Airport " + c + " is used by flights and cannot be removed.");
    if (!m_airports->Remove(c)) throw NotFoundError("Airport " + c + " not found.");
    tx.Commit();
}

Airline FlightManagementService::AddAirline(const Airline& airline)
{
    m_session->RequireAdmin();
    auto a = NormalizeAirline(airline);
    DatabaseManager::Transaction tx(*m_db);
    if (m_airlines->FindByCode(a.code)) throw ConflictError("Airline " + a.code + " already exists.");
    m_airlines->Add(a);
    tx.Commit();
    return a;
}

Airline FlightManagementService::UpdateAirline(const Airline& airline)
{
    m_session->RequireAdmin();
    auto a = NormalizeAirline(airline);
    DatabaseManager::Transaction tx(*m_db);
    if (!m_airlines->Update(a)) throw NotFoundError("Airline " + a.code + " not found.");
    tx.Commit();
    return a;
}

void FlightManagementService::RemoveAirline(const std::string& code)
{
    m_session->RequireAdmin();
    auto c = Validation::ToUpper(Validation::Trim(code));
    DatabaseManager::Transaction tx(*m_db);
    if (m_airlines->IsInUse(c)) throw ConflictError("Airline " + c + " has flights and cannot be removed.");
    if (!m_airlines->Remove(c)) throw NotFoundError("Airline " + c + " not found.");
    tx.Commit();
}

std::vector<AircraftType> FlightManagementService::GetAircraftTypes()
{
    auto lock = m_db->Lock();
    return m_aircraft->GetAll();
}

AircraftType FlightManagementService::AddAircraftType(const AircraftType& type)
{
    m_session->RequireAdmin();
    auto t = NormalizeAircraft(type);
    DatabaseManager::Transaction tx(*m_db);
    if (m_aircraft->FindByCode(t.code)) throw ConflictError("Aircraft type " + t.code + " already exists.");
    m_aircraft->Add(t);
    tx.Commit();
    return *m_aircraft->FindByCode(t.code);
}

AircraftType FlightManagementService::UpdateAircraftType(const AircraftType& type)
{
    m_session->RequireAdmin();
    auto t = NormalizeAircraft(type);
    DatabaseManager::Transaction tx(*m_db);
    auto existing = m_aircraft->FindByCode(t.code);
    if (!existing) throw NotFoundError("Aircraft type " + t.code + " not found.");

    auto sorted = t;
    std::sort(sorted.cabins.begin(), sorted.cabins.end(),
              [](const CabinSection& a, const CabinSection& b) { return a.firstRow < b.firstRow; });
    if (!SameCabins(sorted, *existing))
    {
        int32_t today = m_clock->TodayLocal();
        for (const auto& f : m_flights->FindAll(false))
        {
            if (f.aircraftType != t.code) continue;
            if (!m_reservations->FindDatesWithActiveReservations(f.id, today).empty())
                throw ConflictError("Flight " + f.flightNumber +
                                    " has upcoming bookings on this aircraft; the seat layout cannot be changed.");
        }
    }
    m_aircraft->Update(sorted);
    tx.Commit();
    return *m_aircraft->FindByCode(t.code);
}

void FlightManagementService::RemoveAircraftType(const std::string& code)
{
    m_session->RequireAdmin();
    auto c = Validation::ToUpper(Validation::Trim(code));
    DatabaseManager::Transaction tx(*m_db);
    if (m_aircraft->IsInUse(c)) throw ConflictError("Aircraft type " + c + " is used by flights and cannot be removed.");
    if (!m_aircraft->Remove(c)) throw NotFoundError("Aircraft type " + c + " not found.");
    tx.Commit();
}

Flight FlightManagementService::NormalizeFlight(const Flight& input)
{
    Flight f = input;
    f.flightNumber = Validation::ToUpper(Validation::Trim(f.flightNumber));
    f.airlineCode = Validation::ToUpper(Validation::Trim(f.airlineCode));
    f.fromAirport = Validation::ToUpper(Validation::Trim(f.fromAirport));
    f.toAirport = Validation::ToUpper(Validation::Trim(f.toAirport));
    f.aircraftType = Validation::ToUpper(Validation::Trim(f.aircraftType));

    if (!m_airlines->FindByCode(f.airlineCode)) throw ValidationError("Unknown airline: " + f.airlineCode);

    std::string digits = f.flightNumber.size() > 2 ? f.flightNumber.substr(2) : "";
    bool digitsOk = !digits.empty() && digits.size() <= 4;
    for (char c : digits) digitsOk = digitsOk && std::isdigit(static_cast<unsigned char>(c));
    if (f.flightNumber.compare(0, 2, f.airlineCode) != 0 || !digitsOk)
        throw ValidationError("Flight number must be the airline code followed by 1-4 digits, e.g. " + f.airlineCode + "123.");

    if (!m_airports->FindByCode(f.fromAirport)) throw ValidationError("Unknown origin airport: " + f.fromAirport);
    if (!m_airports->FindByCode(f.toAirport)) throw ValidationError("Unknown destination airport: " + f.toAirport);
    if (f.fromAirport == f.toAirport) throw ValidationError("Origin and destination must be different.");
    if (!m_aircraft->FindByCode(f.aircraftType)) throw ValidationError("Unknown aircraft type: " + f.aircraftType);

    if (!TimeUtil::IsValidMinutes(f.departureMinutes)) throw ValidationError("Invalid departure time.");
    if (f.durationMinutes < 10 || f.durationMinutes > 20 * 60)
        throw ValidationError("Flight duration must be between 10 minutes and 20 hours.");
    if (f.daysOfWeek == 0 || f.daysOfWeek > DaysOfWeek::Daily)
        throw ValidationError("Please select at least one day of the week.");
    if (f.baseFareCents <= 0 || f.baseFareCents > 10'000'000)
        throw ValidationError("Base fare must be between $0.01 and $100,000.");
    if (!DateUtil::IsValid(f.validFrom)) throw ValidationError("Invalid start date.");
    if (f.validTo && (!DateUtil::IsValid(*f.validTo) || *f.validTo < f.validFrom))
        throw ValidationError("End date must be on or after the start date.");

    for (const auto& other : m_flights->FindByFlightNumber(f.flightNumber))
    {
        if (other.id == f.id || !other.isActive || !f.isActive) continue;
        if (PeriodsOverlap(f, other))
            throw ConflictError("Flight " + f.flightNumber + " already has a schedule in this date range.");
    }
    return f;
}

void FlightManagementService::EnsureFutureBookingsStillValid(const Flight& updated, const Flight& original)
{
    auto dates = m_reservations->FindDatesWithActiveReservations(original.id, m_clock->TodayLocal());
    if (dates.empty()) return;

    if (updated.fromAirport != original.fromAirport || updated.toAirport != original.toAirport)
        throw ConflictError("This flight has upcoming bookings; its route cannot be changed.");
    if (updated.aircraftType != original.aircraftType)
        throw ConflictError("This flight has upcoming bookings; its aircraft type cannot be changed.");
    for (int32_t d : dates)
    {
        if (!updated.OperatesOn(d))
            throw ConflictError("There are bookings on " + DateUtil::Format(d) +
                                ". Cancel that date first or keep it in the schedule.");
    }
}

Flight FlightManagementService::GetFlight(int64_t flightId)
{
    auto lock = m_db->Lock();
    auto f = m_flights->FindById(flightId);
    if (!f) throw NotFoundError("Flight not found.");
    return *f;
}

Flight FlightManagementService::AddFlight(const Flight& flight)
{
    m_session->RequireAdmin();
    DatabaseManager::Transaction tx(*m_db);
    Flight f = flight;
    f.id = 0;
    f = NormalizeFlight(f);
    f.id = m_flights->Add(f);
    tx.Commit();
    return f;
}

Flight FlightManagementService::UpdateFlight(const Flight& flight)
{
    m_session->RequireAdmin();
    DatabaseManager::Transaction tx(*m_db);
    auto original = m_flights->FindById(flight.id);
    if (!original) throw NotFoundError("Flight not found.");
    Flight f = NormalizeFlight(flight);
    EnsureFutureBookingsStillValid(f, *original);
    m_flights->Update(f);
    tx.Commit();
    return f;
}

FlightManagementService::RemoveResult FlightManagementService::RemoveFlight(int64_t flightId)
{
    m_session->RequireAdmin();
    DatabaseManager::Transaction tx(*m_db);
    m_reservations->ExpireStaleHolds(m_clock->NowUnix());
    auto f = m_flights->FindById(flightId);
    if (!f) throw NotFoundError("Flight not found.");

    auto dates = m_reservations->FindDatesWithActiveReservations(flightId, m_clock->TodayLocal());
    if (!dates.empty())
        throw ConflictError("Flight " + f->flightNumber + " has upcoming bookings (first on " +
                            DateUtil::Format(dates.front()) + "). Cancel those dates first.");

    RemoveResult result;
    if (m_flights->HasInstances(flightId))
    {
        f->isActive = false;
        m_flights->Update(*f);
        result = RemoveResult::Deactivated;
    }
    else
    {
        m_flights->Remove(flightId);
        result = RemoveResult::Deleted;
    }
    tx.Commit();
    return result;
}

int FlightManagementService::CancelFlightOnDate(int64_t flightId, int32_t date)
{
    m_session->RequireAdmin();
    return m_bookingService->CancelFlightDate(flightId, date);
}

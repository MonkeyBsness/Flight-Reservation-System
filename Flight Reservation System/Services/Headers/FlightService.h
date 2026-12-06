#pragma once

#include "../../Common/Clock.h"
#include "../../Data/DatabaseManager.h"
#include "../../Repositories/IAirportRepository.h"
#include "../../Repositories/IFlightRepository.h"
#include "../../Repositories/IReservationRepository.h"
#include "Dto.h"
#include "PricingPolicy.h"

#include <map>
#include <memory>
#include <optional>
#include <vector>

// Read-side flight catalog: route search, live seat availability, seat maps, and schedules.
class FlightService
{
public:
    FlightService(std::shared_ptr<DatabaseManager> db,
                  std::shared_ptr<IAirportRepository> airports,
                  std::shared_ptr<IAirlineRepository> airlines,
                  std::shared_ptr<IAircraftTypeRepository> aircraft,
                  std::shared_ptr<IFlightRepository> flights,
                  std::shared_ptr<IReservationRepository> reservations,
                  std::shared_ptr<IPricingPolicy> pricing,
                  std::shared_ptr<IClock> clock);

    std::vector<Airport> GetAirports();
    std::vector<Airport> SearchAirports(const std::string& keyword, int limit = 10);
    std::vector<Airline> GetAirlines();
    std::vector<Airport> GetReachableDestinations(const std::string& fromAirport);

    // Finds operating flights matching the criteria with real-time cabin availability and fares.
    std::vector<FlightOffer> SearchFlights(const FlightSearchCriteria& criteria);
    FlightOffer              GetFlightOffer(int64_t flightId, int32_t date);
    // Builds the row-by-row seat map and current occupancy for a flight on a given date.
    SeatMap                  GetSeatMap(int64_t flightId, int32_t date);

    std::vector<FlightScheduleView> GetSchedules(const std::optional<std::string>& fromAirport = std::nullopt,
                                                 const std::optional<std::string>& toAirport = std::nullopt);
    std::vector<FlightOffer> GetDepartures(int32_t date, const std::optional<std::string>& fromAirport = std::nullopt);

    FlightSummary BuildSummary(const Flight& flight, int32_t date);
    FlightOffer   BuildOffer(const Flight& flight, int32_t date);
    AircraftType  RequireAircraft(const std::string& code);
    bool          HasDeparted(const Flight& flight, int32_t date) const;
    // Expires unpaid bookings whose hold window has elapsed, freeing their seats.
    void          ReleaseExpiredHolds();

private:
    Airport RequireAirport(const std::string& code);
    Airline RequireAirline(const std::string& code);

    std::shared_ptr<DatabaseManager>         m_db;
    std::shared_ptr<IAirportRepository>      m_airports;
    std::shared_ptr<IAirlineRepository>      m_airlines;
    std::shared_ptr<IAircraftTypeRepository> m_aircraft;
    std::shared_ptr<IFlightRepository>       m_flights;
    std::shared_ptr<IReservationRepository>  m_reservations;
    std::shared_ptr<IPricingPolicy>          m_pricing;
    std::shared_ptr<IClock>                  m_clock;
};

#pragma once

#include "../../Common/Clock.h"
#include "../../Data/DatabaseManager.h"
#include "../../Repositories/IAirportRepository.h"
#include "../../Repositories/IFlightRepository.h"
#include "../../Repositories/IReservationRepository.h"
#include "BookingService.h"
#include "Dto.h"
#include "UserSession.h"

#include <memory>
#include <vector>

// Admin catalog management for airports, airlines, aircraft types, and flight schedules.
class FlightManagementService
{
public:
    enum class RemoveResult
    {
        Deleted,
        Deactivated
    };

    FlightManagementService(std::shared_ptr<DatabaseManager> db,
                            std::shared_ptr<IAirportRepository> airports,
                            std::shared_ptr<IAirlineRepository> airlines,
                            std::shared_ptr<IAircraftTypeRepository> aircraft,
                            std::shared_ptr<IFlightRepository> flights,
                            std::shared_ptr<IReservationRepository> reservations,
                            std::shared_ptr<BookingService> bookingService,
                            std::shared_ptr<UserSession> session,
                            std::shared_ptr<IClock> clock);

    Airport AddAirport(const Airport& airport);
    Airport UpdateAirport(const Airport& airport);
    void    RemoveAirport(const std::string& code);

    Airline AddAirline(const Airline& airline);
    Airline UpdateAirline(const Airline& airline);
    void    RemoveAirline(const std::string& code);

    std::vector<AircraftType> GetAircraftTypes();
    AircraftType              AddAircraftType(const AircraftType& type);
    AircraftType              UpdateAircraftType(const AircraftType& type);
    void                      RemoveAircraftType(const std::string& code);

    Flight       GetFlight(int64_t flightId);
    Flight       AddFlight(const Flight& flight);
    Flight       UpdateFlight(const Flight& flight);
    // Deletes the flight if unused, or deactivates it if instances already exist.
    RemoveResult RemoveFlight(int64_t flightId);

    // Cancels a specific flight date and all active bookings on it.
    int  CancelFlightOnDate(int64_t flightId, int32_t date);

private:
    Flight NormalizeFlight(const Flight& input);
    void   EnsureFutureBookingsStillValid(const Flight& updated, const Flight& original);

    std::shared_ptr<DatabaseManager>         m_db;
    std::shared_ptr<IAirportRepository>      m_airports;
    std::shared_ptr<IAirlineRepository>      m_airlines;
    std::shared_ptr<IAircraftTypeRepository> m_aircraft;
    std::shared_ptr<IFlightRepository>       m_flights;
    std::shared_ptr<IReservationRepository>  m_reservations;
    std::shared_ptr<BookingService>          m_bookingService;
    std::shared_ptr<UserSession>             m_session;
    std::shared_ptr<IClock>                  m_clock;
};

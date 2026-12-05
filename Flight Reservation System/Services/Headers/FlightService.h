#pragma once

#include "../../Models/Flight.h"
#include <vector>
#include <optional>

struct Trip
{
        int32_t from;
        int32_t to;
        int32_t numOfPassengers;
        uint32_t date;
        int32_t airline;

};

class FlightService
{
public:
    FlightService();

    std::optional<std::vector<Flight>> GetFlights(const Trip& trip);

    //
    std::optional<Flight> SearchFlights(const int flightID);

    int AddFlights(const Flight& flight);

    int RemoveFlights(const Flight& flight);

    int UpdateFlights(const Flight& flight);

    
};
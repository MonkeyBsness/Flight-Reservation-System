#pragma once

#include "../Models/Flight.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// Persistence interface for recurring flight schedules and dated flight instances.
class IFlightRepository
{
public:
    virtual ~IFlightRepository() = default;

    virtual int64_t               Add(const Flight& flight) = 0;
    virtual bool                  Update(const Flight& flight) = 0;
    virtual bool                  Remove(int64_t id) = 0;
    virtual std::optional<Flight> FindById(int64_t id) = 0;
    virtual std::vector<Flight>   FindAll(bool activeOnly) = 0;
    virtual std::vector<Flight>   FindByFlightNumber(const std::string& flightNumber) = 0;
    virtual std::vector<Flight>   FindByRoute(const std::string& from, const std::string& to,
                                              const std::optional<std::string>& airline) = 0;
    virtual std::vector<Flight>   FindDepartingFrom(const std::string& from) = 0;
    // Returns distinct destination airport codes reachable from 'from' on or after the given date.
    virtual std::vector<std::string> FindDestinationCodes(const std::string& from, int32_t onOrAfter) = 0;

    virtual std::optional<FlightInstance> FindInstance(int64_t flightId, int32_t date) = 0;
    virtual std::optional<FlightInstance> FindInstanceById(int64_t instanceId) = 0;
    // Returns the flight instance for a specific date, creating it if it does not yet exist.
    virtual FlightInstance                GetOrCreateInstance(int64_t flightId, int32_t date) = 0;
    virtual void                          SetInstanceStatus(int64_t instanceId, FlightInstanceStatus status) = 0;
    virtual std::vector<FlightInstance>   FindInstances(int64_t flightId, int32_t fromDate) = 0;
    virtual bool                          HasInstances(int64_t flightId) = 0;
};

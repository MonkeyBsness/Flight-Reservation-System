#pragma once

#include "../Common/DateTime.h"
#include "Enums.h"

#include <cstdint>
#include <optional>
#include <string>

// Recurring flight schedule template (route, timetable, fare, and operating days).
class Flight
{
public:
    int64_t                id = 0;
    std::string            flightNumber;
    std::string            airlineCode;
    std::string            fromAirport;
    std::string            toAirport;
    int                    departureMinutes = 0;
    int                    durationMinutes = 0;
    uint8_t                daysOfWeek = DaysOfWeek::Daily;
    std::string            aircraftType;
    int64_t                baseFareCents = 0;
    int32_t                validFrom = 0;
    std::optional<int32_t> validTo;
    bool                   isActive = true;

    // Returns true if this flight is active and scheduled to fly on the given yyyymmdd date.
    bool OperatesOn(int32_t date) const
    {
        if (!isActive) return false;
        if (date < validFrom) return false;
        if (validTo && date > *validTo) return false;
        return DaysOfWeek::Contains(daysOfWeek, DateUtil::DayOfWeek(date));
    }
};

// Concrete flight occurrence on a specific departure date.
class FlightInstance
{
public:
    int64_t              id = 0;
    int64_t              flightId = 0;
    int32_t              departureDate = 0;
    FlightInstanceStatus status = FlightInstanceStatus::Scheduled;
};

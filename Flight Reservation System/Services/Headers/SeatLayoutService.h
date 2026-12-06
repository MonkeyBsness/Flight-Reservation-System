#pragma once

#include "Dto.h"

#include <optional>
#include <string>
#include <vector>

// Stateless helper for validating aircraft cabin layouts and mapping seat indices to labels.
class SeatLayoutService
{
public:
    static constexpr int kMaxSeats = 900;
    static constexpr int kMaxRow = 99;

    // Checks that cabin row ranges, layouts, and total seat counts are valid.
    static void Validate(const AircraftType& type);

    static int TotalSeats(const AircraftType& type);
    static int SeatCount(const AircraftType& type, SeatClass seatClass);
    static std::vector<SeatClass> SeatClasses(const AircraftType& type);

    static std::vector<SeatInfo>  EnumerateSeats(const AircraftType& type);
    static std::optional<SeatInfo> SeatAt(const AircraftType& type, int index);
    static std::optional<int>     IndexOf(const AircraftType& type, const std::string& label);
    static std::string            Label(const AircraftType& type, int index);

    // Constructs a structured SeatMap from an aircraft layout and occupied seat indices.
    static SeatMap BuildSeatMap(const AircraftType& type, const std::vector<int>& occupied);
};

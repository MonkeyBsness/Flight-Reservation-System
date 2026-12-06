#include "pch.h"
#include "Headers/SeatLayoutService.h"
#include "../Common/Errors.h"

#include <algorithm>
#include <cctype>
#include <set>

namespace
{
    std::vector<CabinSection> SortedCabins(const AircraftType& type)
    {
        auto cabins = type.cabins;
        std::sort(cabins.begin(), cabins.end(),
                  [](const CabinSection& a, const CabinSection& b) { return a.firstRow < b.firstRow; });
        return cabins;
    }
}

void SeatLayoutService::Validate(const AircraftType& type)
{
    if (type.code.empty() || type.code.size() > 8)
        throw ValidationError("Aircraft type code must be 1-8 characters.");
    if (type.name.empty())
        throw ValidationError("Aircraft type name is required.");
    if (type.cabins.empty())
        throw ValidationError("An aircraft type needs at least one cabin section.");

    auto cabins = SortedCabins(type);
    int previousLastRow = 0;
    for (const auto& c : cabins)
    {
        if (c.firstRow < 1 || c.lastRow < c.firstRow || c.lastRow > kMaxRow)
            throw ValidationError("Cabin rows must satisfy 1 <= first row <= last row <= 99.");
        if (c.firstRow <= previousLastRow)
            throw ValidationError("Cabin sections must not overlap (row " + std::to_string(c.firstRow) + ").");
        previousLastRow = c.lastRow;

        const auto& layout = c.seatLayout;
        if (layout.empty() || layout.front() == '-' || layout.back() == '-' ||
            layout.find("--") != std::string::npos)
            throw ValidationError("Invalid seat layout \"" + layout + "\". Use letters with '-' for aisles, e.g. ABC-DEF.");
        std::set<char> seen;
        for (char ch : layout)
        {
            if (ch == '-') continue;
            if (ch < 'A' || ch > 'Z')
                throw ValidationError("Seat layout may only contain A-Z and '-'.");
            if (!seen.insert(ch).second)
                throw ValidationError("Seat letter repeated in layout \"" + layout + "\".");
        }
    }

    if (TotalSeats(type) > kMaxSeats)
        throw ValidationError("An aircraft may have at most " + std::to_string(kMaxSeats) + " seats.");
}

int SeatLayoutService::TotalSeats(const AircraftType& type)
{
    int total = 0;
    for (const auto& c : type.cabins) total += c.SeatCount();
    return total;
}

int SeatLayoutService::SeatCount(const AircraftType& type, SeatClass seatClass)
{
    int total = 0;
    for (const auto& c : type.cabins)
        if (c.seatClass == seatClass) total += c.SeatCount();
    return total;
}

std::vector<SeatClass> SeatLayoutService::SeatClasses(const AircraftType& type)
{
    std::set<int> classes;
    for (const auto& c : type.cabins) classes.insert(static_cast<int>(c.seatClass));
    std::vector<SeatClass> out;
    for (int c : classes) out.push_back(static_cast<SeatClass>(c));
    return out;
}

std::vector<SeatInfo> SeatLayoutService::EnumerateSeats(const AircraftType& type)
{
    std::vector<SeatInfo> seats;
    int index = 0;
    for (const auto& cabin : SortedCabins(type))
    {
        for (int row = cabin.firstRow; row <= cabin.lastRow; ++row)
        {
            for (int col = 0; col < static_cast<int>(cabin.seatLayout.size()); ++col)
            {
                char letter = cabin.seatLayout[col];
                if (letter == '-') continue;
                SeatInfo s;
                s.index = index++;
                s.row = row;
                s.letter = letter;
                s.column = col;
                s.label = std::to_string(row) + letter;
                s.seatClass = cabin.seatClass;
                seats.push_back(std::move(s));
            }
        }
    }
    return seats;
}

std::optional<SeatInfo> SeatLayoutService::SeatAt(const AircraftType& type, int index)
{
    if (index < 0) return std::nullopt;
    auto seats = EnumerateSeats(type);
    if (index >= static_cast<int>(seats.size())) return std::nullopt;
    return seats[index];
}

std::optional<int> SeatLayoutService::IndexOf(const AircraftType& type, const std::string& label)
{
    std::string normalized;
    for (char ch : label)
        if (!std::isspace(static_cast<unsigned char>(ch)))
            normalized += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    for (const auto& s : EnumerateSeats(type))
        if (s.label == normalized) return s.index;
    return std::nullopt;
}

std::string SeatLayoutService::Label(const AircraftType& type, int index)
{
    auto seat = SeatAt(type, index);
    return seat ? seat->label : "#" + std::to_string(index);
}

SeatMap SeatLayoutService::BuildSeatMap(const AircraftType& type, const std::vector<int>& occupied)
{
    SeatMap map;
    map.aircraftCode = type.code;
    auto seats = EnumerateSeats(type);
    map.totalSeats = static_cast<int>(seats.size());
    map.occupancy.assign(seats.size(), false);
    for (int idx : occupied)
        if (idx >= 0 && idx < map.totalSeats) map.occupancy[idx] = true;

    auto cabins = SortedCabins(type);
    size_t cursor = 0;
    for (const auto& cabin : cabins)
    {
        for (int row = cabin.firstRow; row <= cabin.lastRow; ++row)
        {
            SeatMapRow r;
            r.rowNumber = row;
            r.seatClass = cabin.seatClass;
            r.layout = cabin.seatLayout;
            while (cursor < seats.size() && seats[cursor].row == row)
            {
                SeatInfo s = seats[cursor++];
                s.isOccupied = map.occupancy[s.index];
                r.seats.push_back(std::move(s));
            }
            map.rows.push_back(std::move(r));
        }
    }
    map.availableSeats = static_cast<int>(std::count(map.occupancy.begin(), map.occupancy.end(), false));
    return map;
}

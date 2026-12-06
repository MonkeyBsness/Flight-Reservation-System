#pragma once

#include <cstdint>
#include <optional>
#include <string>

// Helpers for integer dates stored in yyyymmdd format.
namespace DateUtil
{
    constexpr int32_t Make(int year, int month, int day) { return year * 10000 + month * 100 + day; }
    constexpr int Year(int32_t d)  { return d / 10000; }
    constexpr int Month(int32_t d) { return (d / 100) % 100; }
    constexpr int Day(int32_t d)   { return d % 100; }

    bool    IsValid(int32_t yyyymmdd);
    int64_t ToDays(int32_t yyyymmdd);
    int32_t FromDays(int64_t days);
    int32_t AddDays(int32_t yyyymmdd, int64_t days);
    int     DaysBetween(int32_t from, int32_t to);

    int DayOfWeek(int32_t yyyymmdd);

    std::string            Format(int32_t yyyymmdd);
    std::optional<int32_t> Parse(const std::string& text);
}

namespace TimeUtil
{
    constexpr int MinutesPerDay = 24 * 60;

    constexpr bool IsValidMinutes(int m) { return m >= 0 && m < MinutesPerDay; }
    std::string        Format(int minutesOfDay);
    std::optional<int> Parse(const std::string& text);
    std::string        FormatDuration(int minutes);
    std::string        FormatTimestamp(int64_t unixSeconds);
}

// 7-bit weekday bitmask (bit 0 = Monday .. bit 6 = Sunday).
namespace DaysOfWeek
{
    constexpr uint8_t Mon = 1 << 0, Tue = 1 << 1, Wed = 1 << 2, Thu = 1 << 3,
                      Fri = 1 << 4, Sat = 1 << 5, Sun = 1 << 6;
    constexpr uint8_t Weekdays = Mon | Tue | Wed | Thu | Fri;
    constexpr uint8_t Weekend  = Sat | Sun;
    constexpr uint8_t Daily    = Weekdays | Weekend;

    constexpr bool Contains(uint8_t mask, int dayOfWeek) { return (mask >> dayOfWeek) & 1; }
    std::string    ToString(uint8_t mask);
}

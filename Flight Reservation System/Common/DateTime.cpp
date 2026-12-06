#include "pch.h"
#include "DateTime.h"

#include <cstdio>
#include <ctime>

namespace
{
    bool IsLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

    int DaysInMonth(int y, int m)
    {
        static const int kDays[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
        return (m == 2 && IsLeap(y)) ? 29 : kDays[m - 1];
    }

    bool AllDigits(const std::string& s)
    {
        if (s.empty()) return false;
        for (char c : s)
            if (c < '0' || c > '9') return false;
        return true;
    }
}

namespace DateUtil
{
    bool IsValid(int32_t d)
    {
        int y = Year(d), m = Month(d), day = Day(d);
        if (y < 1900 || y > 2999 || m < 1 || m > 12) return false;
        return day >= 1 && day <= DaysInMonth(y, m);
    }

    int64_t ToDays(int32_t d)
    {
        int64_t y = Year(d);
        const unsigned m = static_cast<unsigned>(Month(d));
        const unsigned day = static_cast<unsigned>(Day(d));
        y -= m <= 2;
        const int64_t era = (y >= 0 ? y : y - 399) / 400;
        const unsigned yoe = static_cast<unsigned>(y - era * 400);
        const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + day - 1;
        const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return era * 146097 + static_cast<int64_t>(doe) - 719468;
    }

    int32_t FromDays(int64_t z)
    {
        z += 719468;
        const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
        const unsigned doe = static_cast<unsigned>(z - era * 146097);
        const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
        const int64_t y = static_cast<int64_t>(yoe) + era * 400;
        const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
        const unsigned mp = (5 * doy + 2) / 153;
        const unsigned day = doy - (153 * mp + 2) / 5 + 1;
        const unsigned m = mp < 10 ? mp + 3 : mp - 9;
        return Make(static_cast<int>(y + (m <= 2)), static_cast<int>(m), static_cast<int>(day));
    }

    int32_t AddDays(int32_t d, int64_t days) { return FromDays(ToDays(d) + days); }

    int DaysBetween(int32_t from, int32_t to) { return static_cast<int>(ToDays(to) - ToDays(from)); }

    int DayOfWeek(int32_t d)
    {
        int64_t w = (ToDays(d) + 3) % 7;
        if (w < 0) w += 7;
        return static_cast<int>(w);
    }

    std::string Format(int32_t d)
    {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", Year(d), Month(d), Day(d));
        return buf;
    }

    std::optional<int32_t> Parse(const std::string& text)
    {
        std::string digits;
        if (text.size() == 10 && text[4] == '-' && text[7] == '-')
            digits = text.substr(0, 4) + text.substr(5, 2) + text.substr(8, 2);
        else if (text.size() == 8)
            digits = text;
        if (!AllDigits(digits)) return std::nullopt;
        int32_t value = std::stoi(digits);
        if (!IsValid(value)) return std::nullopt;
        return value;
    }
}

namespace TimeUtil
{
    std::string Format(int m)
    {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%02d:%02d", m / 60, m % 60);
        return buf;
    }

    std::optional<int> Parse(const std::string& text)
    {
        auto colon = text.find(':');
        if (colon == std::string::npos) return std::nullopt;
        std::string h = text.substr(0, colon), mm = text.substr(colon + 1);
        if (!AllDigits(h) || h.size() > 2 || !AllDigits(mm) || mm.size() != 2) return std::nullopt;
        int hours = std::stoi(h), minutes = std::stoi(mm);
        if (hours > 23 || minutes > 59) return std::nullopt;
        return hours * 60 + minutes;
    }

    std::string FormatTimestamp(int64_t unixSeconds)
    {
        std::time_t t = static_cast<std::time_t>(unixSeconds);
        std::tm tm{};
#ifdef _WIN32
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d",
                      tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min);
        return buf;
    }

    std::string FormatDuration(int minutes)
    {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%dh %02dm", minutes / 60, minutes % 60);
        return buf;
    }
}

namespace DaysOfWeek
{
    std::string ToString(uint8_t mask)
    {
        if ((mask & Daily) == Daily) return "Daily";
        if (mask == Weekdays) return "Weekdays";
        if (mask == Weekend) return "Weekends";
        static const char* kNames[] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };
        std::string result;
        for (int i = 0; i < 7; ++i)
        {
            if (!Contains(mask, i)) continue;
            if (!result.empty()) result += ' ';
            result += kNames[i];
        }
        return result;
    }
}

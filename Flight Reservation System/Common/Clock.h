#pragma once

#include "DateTime.h"

#include <cstdint>
#include <ctime>

// Time abstraction used by services to enable deterministic testing.
class IClock
{
public:
    virtual ~IClock() = default;

    virtual int64_t NowUnix() const = 0;
    virtual int32_t TodayLocal() const = 0;
    virtual int     MinutesNowLocal() const = 0;
};

class SystemClock : public IClock
{
public:
    int64_t NowUnix() const override { return static_cast<int64_t>(std::time(nullptr)); }

    int32_t TodayLocal() const override
    {
        std::tm tm = Local();
        return DateUtil::Make(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    }

    int MinutesNowLocal() const override
    {
        std::tm tm = Local();
        return tm.tm_hour * 60 + tm.tm_min;
    }

private:
    static std::tm Local()
    {
        std::time_t t = std::time(nullptr);
        std::tm tm{};
#ifdef _WIN32
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        return tm;
    }
};

// Controllable clock implementation for unit tests.
class FixedClock : public IClock
{
public:
    FixedClock(int32_t date, int minutes, int64_t unix = 1'800'000'000)
        : m_date(date), m_minutes(minutes), m_unix(unix) {}

    int64_t NowUnix() const override       { return m_unix; }
    int32_t TodayLocal() const override    { return m_date; }
    int     MinutesNowLocal() const override { return m_minutes; }

    void Set(int32_t date, int minutes) { m_date = date; m_minutes = minutes; }
    void AdvanceSeconds(int64_t s)      { m_unix += s; }

private:
    int32_t m_date;
    int     m_minutes;
    int64_t m_unix;
};

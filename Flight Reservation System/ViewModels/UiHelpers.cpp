#include "pch.h"
#include "UiHelpers.h"

#include <cctype>
#include <ctime>

namespace Ui
{
    winrt::Windows::Foundation::DateTime ToDateTime(int32_t d)
    {
        std::tm tm{};
        tm.tm_year = DateUtil::Year(d) - 1900;
        tm.tm_mon = DateUtil::Month(d) - 1;
        tm.tm_mday = DateUtil::Day(d);
        tm.tm_hour = 12;
        tm.tm_isdst = -1;
        return winrt::clock::from_time_t(std::mktime(&tm));
    }

    int32_t FromDateTime(winrt::Windows::Foundation::DateTime const& value)
    {
        std::time_t t = winrt::clock::to_time_t(value);
        std::tm tm{};
        localtime_s(&tm, &t);
        return DateUtil::Make(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    }

    winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> ToDateRef(int32_t d)
    {
        if (!DateUtil::IsValid(d)) return nullptr;
        return winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime>{ ToDateTime(d) };
    }

    int32_t FromDateRef(winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> const& value)
    {
        if (!value) return 0;
        return FromDateTime(value.Value());
    }

    std::string LongDate(int32_t d)
    {
        static const char* kDays[] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };
        static const char* kMonths[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                         "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
        if (!DateUtil::IsValid(d)) return "";
        return std::string(kDays[DateUtil::DayOfWeek(d)]) + ", " + kMonths[DateUtil::Month(d) - 1] + " " +
               std::to_string(DateUtil::Day(d)) + ", " + std::to_string(DateUtil::Year(d));
    }

    std::string AirportLabel(Airport const& a) { return a.city + " (" + a.code + ")"; }

    std::string AirportOption(Airport const& a) { return a.city + " (" + a.code + ") - " + a.name; }

    std::string FlightTimes(FlightSummary const& f)
    {
        std::string s = TimeUtil::Format(f.departureMinutes) + " - " + TimeUtil::Format(f.arrivalMinutes);
        int days = DateUtil::DaysBetween(f.departureDate, f.arrivalDate);
        if (days > 0) s += " (+" + std::to_string(days) + ")";
        return s;
    }

    std::string Passengers(int count)
    {
        return std::to_string(count) + (count == 1 ? " passenger" : " passengers");
    }

    std::string Pad(std::string const& s, size_t width)
    {
        if (s.size() >= width) return s + " ";
        return s + std::string(width - s.size(), ' ');
    }

    std::string Trim(std::string const& s)
    {
        size_t b = 0, e = s.size();
        while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
        while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
        return s.substr(b, e - b);
    }

    std::string Lower(std::string s)
    {
        for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }

    std::optional<std::string> ParseAirportCode(std::string const& text)
    {
        auto isCode = [](std::string const& c) {
            if (c.size() != 3) return false;
            for (char ch : c)
                if (!std::isalpha(static_cast<unsigned char>(ch))) return false;
            return true;
        };
        auto open = text.find('(');
        if (open != std::string::npos && text.size() > open + 4 && text[open + 4] == ')')
        {
            std::string code = text.substr(open + 1, 3);
            if (isCode(code))
            {
                for (auto& ch : code) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                return code;
            }
        }
        std::string t = Trim(text);
        if (isCode(t))
        {
            for (auto& ch : t) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            return t;
        }
        return std::nullopt;
    }

    void Fill(winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> const& target,
              std::vector<std::string> const& items)
    {
        target.Clear();
        for (auto const& s : items) target.Append(Box(s));
    }
}

#pragma once

#include "../Common/AppHost.h"
#include "../Common/DateTime.h"
#include "../Common/Errors.h"
#include "../Services/Headers/Dto.h"

#include <cstdint>
#include <exception>
#include <optional>
#include <string>
#include <vector>

namespace Ui
{
    using winrt::Microsoft::UI::Xaml::Visibility;

    inline winrt::hstring H(std::string const& s) { return winrt::to_hstring(s); }
    inline std::string    S(winrt::hstring const& h) { return winrt::to_string(h); }
    inline winrt::Windows::Foundation::IInspectable Box(std::string const& s) { return winrt::box_value(winrt::to_hstring(s)); }
    inline Visibility Vis(bool visible) { return visible ? Visibility::Visible : Visibility::Collapsed; }

    inline winrt::Windows::Foundation::IReference<bool> BoolRef(bool value)
    {
        return winrt::Windows::Foundation::IReference<bool>{ value };
    }
    inline bool FromBoolRef(winrt::Windows::Foundation::IReference<bool> const& value)
    {
        return value ? value.Value() : false;
    }

    winrt::Windows::Foundation::DateTime ToDateTime(int32_t yyyymmdd);
    int32_t FromDateTime(winrt::Windows::Foundation::DateTime const& value);
    winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> ToDateRef(int32_t yyyymmdd);
    int32_t FromDateRef(winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> const& value);

    // Executes a backend call and converts thrown exceptions into a user-facing error message.
    template <typename F>
    std::string Try(F&& action)
    {
        try
        {
            action();
            return {};
        }
        catch (AppError const& e) { return e.what(); }
        catch (winrt::hresult_error const& e) { return winrt::to_string(e.message()); }
        catch (std::exception const& e) { return std::string("Unexpected error: ") + e.what(); }
    }

    std::string LongDate(int32_t yyyymmdd);
    std::string AirportLabel(Airport const& a);
    std::string AirportOption(Airport const& a);
    std::string FlightTimes(FlightSummary const& f);
    std::string Passengers(int count);
    std::string Pad(std::string const& s, size_t width);

    std::optional<std::string> ParseAirportCode(std::string const& text);
    std::string Trim(std::string const& s);
    std::string Lower(std::string s);

    void Fill(winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> const& target,
              std::vector<std::string> const& items);
}

#pragma once

#include "FlightItem.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"
#include <functional>

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct FlightItem : FlightItemT<FlightItem>, BindableBase<FlightItem>
    {
        FlightItem();

        winrt::hstring Times() const { return m_times; }
        void SetTimes(winrt::hstring const& value) { SetProperty(m_times, value, L"Times"); }
        winrt::hstring FlightLine() const { return m_flightLine; }
        void SetFlightLine(winrt::hstring const& value) { SetProperty(m_flightLine, value, L"FlightLine"); }
        winrt::hstring RouteLine() const { return m_routeLine; }
        void SetRouteLine(winrt::hstring const& value) { SetProperty(m_routeLine, value, L"RouteLine"); }
        winrt::hstring EconomyText() const { return m_economyText; }
        void SetEconomyText(winrt::hstring const& value) { SetProperty(m_economyText, value, L"EconomyText"); }
        winrt::Microsoft::UI::Xaml::Visibility EconomyVisibility() const { return m_economyVisibility; }
        void SetEconomyVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_economyVisibility, value, L"EconomyVisibility"); }
        winrt::hstring PremiumText() const { return m_premiumText; }
        void SetPremiumText(winrt::hstring const& value) { SetProperty(m_premiumText, value, L"PremiumText"); }
        winrt::Microsoft::UI::Xaml::Visibility PremiumVisibility() const { return m_premiumVisibility; }
        void SetPremiumVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_premiumVisibility, value, L"PremiumVisibility"); }
        winrt::hstring BusinessText() const { return m_businessText; }
        void SetBusinessText(winrt::hstring const& value) { SetProperty(m_businessText, value, L"BusinessText"); }
        winrt::Microsoft::UI::Xaml::Visibility BusinessVisibility() const { return m_businessVisibility; }
        void SetBusinessVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_businessVisibility, value, L"BusinessVisibility"); }
        winrt::hstring FirstText() const { return m_firstText; }
        void SetFirstText(winrt::hstring const& value) { SetProperty(m_firstText, value, L"FirstText"); }
        winrt::Microsoft::UI::Xaml::Visibility FirstVisibility() const { return m_firstVisibility; }
        void SetFirstVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_firstVisibility, value, L"FirstVisibility"); }

        void SelectEconomy();
        void SelectPremium();
        void SelectBusiness();
        void SelectFirst();

        void Init(FlightOffer const& offer, int passengers, std::function<void(SeatClass)> onSelect);

    private:
        winrt::hstring m_times;
        winrt::hstring m_flightLine;
        winrt::hstring m_routeLine;
        winrt::hstring m_economyText;
        winrt::Microsoft::UI::Xaml::Visibility m_economyVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;
        winrt::hstring m_premiumText;
        winrt::Microsoft::UI::Xaml::Visibility m_premiumVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;
        winrt::hstring m_businessText;
        winrt::Microsoft::UI::Xaml::Visibility m_businessVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;
        winrt::hstring m_firstText;
        winrt::Microsoft::UI::Xaml::Visibility m_firstVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;

        std::function<void(SeatClass)> m_onSelect;
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct FlightItem : FlightItemT<FlightItem, implementation::FlightItem>
    {
    };
}

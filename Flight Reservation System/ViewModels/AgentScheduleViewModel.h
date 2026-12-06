#pragma once

#include "AgentScheduleViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct AgentScheduleViewModel : AgentScheduleViewModelT<AgentScheduleViewModel>, BindableBase<AgentScheduleViewModel>
    {
        AgentScheduleViewModel();

        winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> Date() const { return m_date; }
        void Date(winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> const& value) { m_date = value; }
        void SetDate(winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> const& value) { SetProperty(m_date, value, L"Date"); }
        winrt::hstring AirportFilter() const { return m_airportFilter; }
        void AirportFilter(winrt::hstring const& value) { m_airportFilter = value; }
        void SetAirportFilter(winrt::hstring const& value) { SetProperty(m_airportFilter, value, L"AirportFilter"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> Departures() const { return m_departures; }
        int32_t SelectedIndex() const { return m_selectedIndex; }
        void SelectedIndex(int32_t value);
        void SetSelectedIndex(int32_t value) { SetProperty(m_selectedIndex, value, L"SelectedIndex"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> Manifest() const { return m_manifest; }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> Timetable() const { return m_timetable; }
        winrt::hstring Status() const { return m_status; }
        void SetStatus(winrt::hstring const& value) { SetProperty(m_status, value, L"Status"); }

        void Load();

    private:
        winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> m_date{ nullptr };
        winrt::hstring m_airportFilter;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_departures = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_selectedIndex = -1;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_manifest = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_timetable = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        winrt::hstring m_status;

        std::vector<FlightOffer> m_departureOffers;
        int32_t m_loadedDate = 0;
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct AgentScheduleViewModel : AgentScheduleViewModelT<AgentScheduleViewModel, implementation::AgentScheduleViewModel>
    {
    };
}

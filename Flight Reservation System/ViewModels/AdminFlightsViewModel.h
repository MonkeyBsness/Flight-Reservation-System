#pragma once

#include "AdminFlightsViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct AdminFlightsViewModel : AdminFlightsViewModelT<AdminFlightsViewModel>, BindableBase<AdminFlightsViewModel>
    {
        AdminFlightsViewModel();

        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> Items() const { return m_items; }
        int32_t SelectedIndex() const { return m_selectedIndex; }
        void SelectedIndex(int32_t value);
        void SetSelectedIndex(int32_t value) { SetProperty(m_selectedIndex, value, L"SelectedIndex"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> AirlineOptions() const { return m_airlineOptions; }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> AirportOptions() const { return m_airportOptions; }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> AircraftOptions() const { return m_aircraftOptions; }
        winrt::hstring FormTitle() const { return m_formTitle; }
        void SetFormTitle(winrt::hstring const& value) { SetProperty(m_formTitle, value, L"FormTitle"); }
        winrt::hstring FlightNumber() const { return m_flightNumber; }
        void FlightNumber(winrt::hstring const& value) { m_flightNumber = value; }
        void SetFlightNumber(winrt::hstring const& value) { SetProperty(m_flightNumber, value, L"FlightNumber"); }
        int32_t AirlineIndex() const { return m_airlineIndex; }
        void AirlineIndex(int32_t value) { m_airlineIndex = value; }
        void SetAirlineIndex(int32_t value) { SetProperty(m_airlineIndex, value, L"AirlineIndex"); }
        int32_t FromIndex() const { return m_fromIndex; }
        void FromIndex(int32_t value) { m_fromIndex = value; }
        void SetFromIndex(int32_t value) { SetProperty(m_fromIndex, value, L"FromIndex"); }
        int32_t ToIndex() const { return m_toIndex; }
        void ToIndex(int32_t value) { m_toIndex = value; }
        void SetToIndex(int32_t value) { SetProperty(m_toIndex, value, L"ToIndex"); }
        int32_t AircraftIndex() const { return m_aircraftIndex; }
        void AircraftIndex(int32_t value) { m_aircraftIndex = value; }
        void SetAircraftIndex(int32_t value) { SetProperty(m_aircraftIndex, value, L"AircraftIndex"); }
        winrt::hstring DepartureTime() const { return m_departureTime; }
        void DepartureTime(winrt::hstring const& value) { m_departureTime = value; }
        void SetDepartureTime(winrt::hstring const& value) { SetProperty(m_departureTime, value, L"DepartureTime"); }
        winrt::hstring DurationMinutes() const { return m_durationMinutes; }
        void DurationMinutes(winrt::hstring const& value) { m_durationMinutes = value; }
        void SetDurationMinutes(winrt::hstring const& value) { SetProperty(m_durationMinutes, value, L"DurationMinutes"); }
        winrt::hstring BaseFare() const { return m_baseFare; }
        void BaseFare(winrt::hstring const& value) { m_baseFare = value; }
        void SetBaseFare(winrt::hstring const& value) { SetProperty(m_baseFare, value, L"BaseFare"); }
        winrt::hstring ValidFrom() const { return m_validFrom; }
        void ValidFrom(winrt::hstring const& value) { m_validFrom = value; }
        void SetValidFrom(winrt::hstring const& value) { SetProperty(m_validFrom, value, L"ValidFrom"); }
        winrt::hstring ValidTo() const { return m_validTo; }
        void ValidTo(winrt::hstring const& value) { m_validTo = value; }
        void SetValidTo(winrt::hstring const& value) { SetProperty(m_validTo, value, L"ValidTo"); }
        winrt::Windows::Foundation::IReference<bool> Mon() const { return Ui::BoolRef(m_mon); }
        void Mon(winrt::Windows::Foundation::IReference<bool> const& value) { m_mon = Ui::FromBoolRef(value); }
        void SetMon(bool value) { SetProperty(m_mon, value, L"Mon"); }
        winrt::Windows::Foundation::IReference<bool> Tue() const { return Ui::BoolRef(m_tue); }
        void Tue(winrt::Windows::Foundation::IReference<bool> const& value) { m_tue = Ui::FromBoolRef(value); }
        void SetTue(bool value) { SetProperty(m_tue, value, L"Tue"); }
        winrt::Windows::Foundation::IReference<bool> Wed() const { return Ui::BoolRef(m_wed); }
        void Wed(winrt::Windows::Foundation::IReference<bool> const& value) { m_wed = Ui::FromBoolRef(value); }
        void SetWed(bool value) { SetProperty(m_wed, value, L"Wed"); }
        winrt::Windows::Foundation::IReference<bool> Thu() const { return Ui::BoolRef(m_thu); }
        void Thu(winrt::Windows::Foundation::IReference<bool> const& value) { m_thu = Ui::FromBoolRef(value); }
        void SetThu(bool value) { SetProperty(m_thu, value, L"Thu"); }
        winrt::Windows::Foundation::IReference<bool> Fri() const { return Ui::BoolRef(m_fri); }
        void Fri(winrt::Windows::Foundation::IReference<bool> const& value) { m_fri = Ui::FromBoolRef(value); }
        void SetFri(bool value) { SetProperty(m_fri, value, L"Fri"); }
        winrt::Windows::Foundation::IReference<bool> Sat() const { return Ui::BoolRef(m_sat); }
        void Sat(winrt::Windows::Foundation::IReference<bool> const& value) { m_sat = Ui::FromBoolRef(value); }
        void SetSat(bool value) { SetProperty(m_sat, value, L"Sat"); }
        winrt::Windows::Foundation::IReference<bool> Sun() const { return Ui::BoolRef(m_sun); }
        void Sun(winrt::Windows::Foundation::IReference<bool> const& value) { m_sun = Ui::FromBoolRef(value); }
        void SetSun(bool value) { SetProperty(m_sun, value, L"Sun"); }
        winrt::Windows::Foundation::IReference<bool> Active() const { return Ui::BoolRef(m_active); }
        void Active(winrt::Windows::Foundation::IReference<bool> const& value) { m_active = Ui::FromBoolRef(value); }
        void SetActive(bool value) { SetProperty(m_active, value, L"Active"); }
        winrt::hstring CancelDate() const { return m_cancelDate; }
        void CancelDate(winrt::hstring const& value) { m_cancelDate = value; }
        void SetCancelDate(winrt::hstring const& value) { SetProperty(m_cancelDate, value, L"CancelDate"); }
        winrt::hstring Status() const { return m_status; }
        void SetStatus(winrt::hstring const& value) { SetProperty(m_status, value, L"Status"); }

        void Refresh();
        void NewFlight();
        void SaveFlight();
        void RemoveFlight();
        void CancelOnDate();

    private:
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_items = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_selectedIndex = -1;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_airlineOptions = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_airportOptions = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_aircraftOptions = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        winrt::hstring m_formTitle;
        winrt::hstring m_flightNumber;
        int32_t m_airlineIndex = 0;
        int32_t m_fromIndex = 0;
        int32_t m_toIndex = 0;
        int32_t m_aircraftIndex = 0;
        winrt::hstring m_departureTime;
        winrt::hstring m_durationMinutes;
        winrt::hstring m_baseFare;
        winrt::hstring m_validFrom;
        winrt::hstring m_validTo;
        bool m_mon = false;
        bool m_tue = false;
        bool m_wed = false;
        bool m_thu = false;
        bool m_fri = false;
        bool m_sat = false;
        bool m_sun = false;
        bool m_active = false;
        winrt::hstring m_cancelDate;
        winrt::hstring m_status;

        std::vector<FlightScheduleView> m_schedules;
        std::vector<Airline> m_airlines;
        std::vector<Airport> m_airports;
        std::vector<AircraftType> m_aircraftTypes;
        void LoadForm(Flight const& f);
        void LoadList(int64_t keepFlightId);
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct AdminFlightsViewModel : AdminFlightsViewModelT<AdminFlightsViewModel, implementation::AdminFlightsViewModel>
    {
    };
}

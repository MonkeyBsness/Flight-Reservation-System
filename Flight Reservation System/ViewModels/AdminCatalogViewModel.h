#pragma once

#include "AdminCatalogViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct AdminCatalogViewModel : AdminCatalogViewModelT<AdminCatalogViewModel>, BindableBase<AdminCatalogViewModel>
    {
        AdminCatalogViewModel();

        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> AirportItems() const { return m_airportItems; }
        int32_t AirportIndex() const { return m_airportIndex; }
        void AirportIndex(int32_t value);
        void SetAirportIndex(int32_t value) { SetProperty(m_airportIndex, value, L"AirportIndex"); }
        winrt::hstring AirportCode() const { return m_airportCode; }
        void AirportCode(winrt::hstring const& value) { m_airportCode = value; }
        void SetAirportCode(winrt::hstring const& value) { SetProperty(m_airportCode, value, L"AirportCode"); }
        winrt::hstring AirportName() const { return m_airportName; }
        void AirportName(winrt::hstring const& value) { m_airportName = value; }
        void SetAirportName(winrt::hstring const& value) { SetProperty(m_airportName, value, L"AirportName"); }
        winrt::hstring AirportCity() const { return m_airportCity; }
        void AirportCity(winrt::hstring const& value) { m_airportCity = value; }
        void SetAirportCity(winrt::hstring const& value) { SetProperty(m_airportCity, value, L"AirportCity"); }
        winrt::hstring AirportCountry() const { return m_airportCountry; }
        void AirportCountry(winrt::hstring const& value) { m_airportCountry = value; }
        void SetAirportCountry(winrt::hstring const& value) { SetProperty(m_airportCountry, value, L"AirportCountry"); }
        winrt::hstring AirportUtcOffset() const { return m_airportUtcOffset; }
        void AirportUtcOffset(winrt::hstring const& value) { m_airportUtcOffset = value; }
        void SetAirportUtcOffset(winrt::hstring const& value) { SetProperty(m_airportUtcOffset, value, L"AirportUtcOffset"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> AirlineItems() const { return m_airlineItems; }
        int32_t AirlineIndex() const { return m_airlineIndex; }
        void AirlineIndex(int32_t value);
        void SetAirlineIndex(int32_t value) { SetProperty(m_airlineIndex, value, L"AirlineIndex"); }
        winrt::hstring AirlineCode() const { return m_airlineCode; }
        void AirlineCode(winrt::hstring const& value) { m_airlineCode = value; }
        void SetAirlineCode(winrt::hstring const& value) { SetProperty(m_airlineCode, value, L"AirlineCode"); }
        winrt::hstring AirlineName() const { return m_airlineName; }
        void AirlineName(winrt::hstring const& value) { m_airlineName = value; }
        void SetAirlineName(winrt::hstring const& value) { SetProperty(m_airlineName, value, L"AirlineName"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> AircraftItems() const { return m_aircraftItems; }
        int32_t AircraftIndex() const { return m_aircraftIndex; }
        void AircraftIndex(int32_t value);
        void SetAircraftIndex(int32_t value) { SetProperty(m_aircraftIndex, value, L"AircraftIndex"); }
        winrt::hstring AircraftCode() const { return m_aircraftCode; }
        void AircraftCode(winrt::hstring const& value) { m_aircraftCode = value; }
        void SetAircraftCode(winrt::hstring const& value) { SetProperty(m_aircraftCode, value, L"AircraftCode"); }
        winrt::hstring AircraftName() const { return m_aircraftName; }
        void AircraftName(winrt::hstring const& value) { m_aircraftName = value; }
        void SetAircraftName(winrt::hstring const& value) { SetProperty(m_aircraftName, value, L"AircraftName"); }
        winrt::hstring AircraftCabins() const { return m_aircraftCabins; }
        void AircraftCabins(winrt::hstring const& value) { m_aircraftCabins = value; }
        void SetAircraftCabins(winrt::hstring const& value) { SetProperty(m_aircraftCabins, value, L"AircraftCabins"); }
        winrt::hstring Status() const { return m_status; }
        void SetStatus(winrt::hstring const& value) { SetProperty(m_status, value, L"Status"); }

        void NewAirport();
        void SaveAirport();
        void RemoveAirport();
        void NewAirline();
        void SaveAirline();
        void RemoveAirline();
        void NewAircraft();
        void SaveAircraft();
        void RemoveAircraft();

    private:
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_airportItems = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_airportIndex = -1;
        winrt::hstring m_airportCode;
        winrt::hstring m_airportName;
        winrt::hstring m_airportCity;
        winrt::hstring m_airportCountry;
        winrt::hstring m_airportUtcOffset;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_airlineItems = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_airlineIndex = -1;
        winrt::hstring m_airlineCode;
        winrt::hstring m_airlineName;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_aircraftItems = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_aircraftIndex = -1;
        winrt::hstring m_aircraftCode;
        winrt::hstring m_aircraftName;
        winrt::hstring m_aircraftCabins;
        winrt::hstring m_status;

        std::vector<Airport> m_airports;
        std::vector<Airline> m_airlines;
        std::vector<AircraftType> m_types;
        void LoadAll();
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct AdminCatalogViewModel : AdminCatalogViewModelT<AdminCatalogViewModel, implementation::AdminCatalogViewModel>
    {
    };
}

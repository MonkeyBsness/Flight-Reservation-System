#pragma once

#include "SearchViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct SearchViewModel : SearchViewModelT<SearchViewModel>, BindableBase<SearchViewModel>
    {
        SearchViewModel();

        int32_t TripType() const { return m_tripType; }
        void TripType(int32_t value);
        void SetTripType(int32_t value) { SetProperty(m_tripType, value, L"TripType"); }
        winrt::Microsoft::UI::Xaml::Visibility ReturnVisibility() const { return m_returnVisibility; }
        void SetReturnVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_returnVisibility, value, L"ReturnVisibility"); }
        winrt::hstring OriginText() const { return m_originText; }
        void OriginText(winrt::hstring const& value) { m_originText = value; }
        void SetOriginText(winrt::hstring const& value) { SetProperty(m_originText, value, L"OriginText"); }
        winrt::hstring DestinationText() const { return m_destinationText; }
        void DestinationText(winrt::hstring const& value) { m_destinationText = value; }
        void SetDestinationText(winrt::hstring const& value) { SetProperty(m_destinationText, value, L"DestinationText"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> OriginSuggestions() const { return m_originSuggestions; }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> DestinationSuggestions() const { return m_destinationSuggestions; }
        winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> DepartDate() const { return m_departDate; }
        void DepartDate(winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> const& value) { m_departDate = value; }
        void SetDepartDate(winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> const& value) { SetProperty(m_departDate, value, L"DepartDate"); }
        winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> ReturnDate() const { return m_returnDate; }
        void ReturnDate(winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> const& value) { m_returnDate = value; }
        void SetReturnDate(winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> const& value) { SetProperty(m_returnDate, value, L"ReturnDate"); }
        winrt::Windows::Foundation::DateTime MinDate() const { return m_minDate; }
        void SetMinDate(winrt::Windows::Foundation::DateTime const& value) { SetProperty(m_minDate, value, L"MinDate"); }
        winrt::Windows::Foundation::DateTime MaxDate() const { return m_maxDate; }
        void SetMaxDate(winrt::Windows::Foundation::DateTime const& value) { SetProperty(m_maxDate, value, L"MaxDate"); }
        int32_t PassengerIndex() const { return m_passengerIndex; }
        void PassengerIndex(int32_t value) { m_passengerIndex = value; }
        void SetPassengerIndex(int32_t value) { SetProperty(m_passengerIndex, value, L"PassengerIndex"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> AirlineOptions() const { return m_airlineOptions; }
        int32_t AirlineIndex() const { return m_airlineIndex; }
        void AirlineIndex(int32_t value) { m_airlineIndex = value; }
        void SetAirlineIndex(int32_t value) { SetProperty(m_airlineIndex, value, L"AirlineIndex"); }
        winrt::hstring ErrorMessage() const { return m_errorMessage; }
        void SetErrorMessage(winrt::hstring const& value) { SetProperty(m_errorMessage, value, L"ErrorMessage"); }

        void RefreshOriginSuggestions(winrt::hstring const& text);
        void RefreshDestinationSuggestions(winrt::hstring const& text);
        void ChooseOrigin(winrt::hstring const& text);
        void ChooseDestination(winrt::hstring const& text);
        void Swap();
        void Search();

    private:
        int32_t m_tripType = 0;
        winrt::Microsoft::UI::Xaml::Visibility m_returnVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;
        winrt::hstring m_originText;
        winrt::hstring m_destinationText;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_originSuggestions = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_destinationSuggestions = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> m_departDate{ nullptr };
        winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> m_returnDate{ nullptr };
        winrt::Windows::Foundation::DateTime m_minDate{};
        winrt::Windows::Foundation::DateTime m_maxDate{};
        int32_t m_passengerIndex = 0;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_airlineOptions = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_airlineIndex = 0;
        winrt::hstring m_errorMessage;

        std::vector<Airport> m_airports;
        std::vector<Airline> m_airlines;
        std::string m_originCode;
        std::string m_destinationCode;
        Airport const* FindAirport(std::string const& code) const;
        std::optional<std::string> Resolve(std::string const& text, std::vector<Airport> const& source) const;
        std::vector<Airport> DestinationsFor(std::string const& originCode) const;
        std::vector<std::string> BuildOptions(std::vector<Airport> const& source, std::string const& filter) const;
        void SetError(std::string const& message) { SetErrorMessage(Ui::H(message)); }
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct SearchViewModel : SearchViewModelT<SearchViewModel, implementation::SearchViewModel>
    {
    };
}

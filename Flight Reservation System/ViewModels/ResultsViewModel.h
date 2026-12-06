#pragma once

#include "ResultsViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct ResultsViewModel : ResultsViewModelT<ResultsViewModel>, BindableBase<ResultsViewModel>
    {
        ResultsViewModel();

        winrt::hstring Heading() const { return m_heading; }
        void SetHeading(winrt::hstring const& value) { SetProperty(m_heading, value, L"Heading"); }
        winrt::hstring SubHeading() const { return m_subHeading; }
        void SetSubHeading(winrt::hstring const& value) { SetProperty(m_subHeading, value, L"SubHeading"); }
        winrt::hstring OutboundSummary() const { return m_outboundSummary; }
        void SetOutboundSummary(winrt::hstring const& value) { SetProperty(m_outboundSummary, value, L"OutboundSummary"); }
        winrt::Microsoft::UI::Xaml::Visibility OutboundVisibility() const { return m_outboundVisibility; }
        void SetOutboundVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_outboundVisibility, value, L"OutboundVisibility"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> Flights() const { return m_flights; }
        int32_t SortIndex() const { return m_sortIndex; }
        void SortIndex(int32_t value);
        void SetSortIndex(int32_t value) { SetProperty(m_sortIndex, value, L"SortIndex"); }
        winrt::hstring Message() const { return m_message; }
        void SetMessage(winrt::hstring const& value) { SetProperty(m_message, value, L"Message"); }

        void ChangeOutbound();

    private:
        winrt::hstring m_heading;
        winrt::hstring m_subHeading;
        winrt::hstring m_outboundSummary;
        winrt::Microsoft::UI::Xaml::Visibility m_outboundVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_flights = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_sortIndex = 0;
        winrt::hstring m_message;

        std::vector<FlightOffer> m_offers;
        int m_passengers = 1;
        int m_leg = 0;
        void Rebuild();
        void Select(int64_t flightId, SeatClass seatClass);
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct ResultsViewModel : ResultsViewModelT<ResultsViewModel, implementation::ResultsViewModel>
    {
    };
}

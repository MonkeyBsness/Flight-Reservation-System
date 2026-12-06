#pragma once

#include "AgentBookingsViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct AgentBookingsViewModel : AgentBookingsViewModelT<AgentBookingsViewModel>, BindableBase<AgentBookingsViewModel>
    {
        AgentBookingsViewModel();

        winrt::hstring Query() const { return m_query; }
        void Query(winrt::hstring const& value) { m_query = value; }
        void SetQuery(winrt::hstring const& value) { SetProperty(m_query, value, L"Query"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> Results() const { return m_results; }
        int32_t SelectedIndex() const { return m_selectedIndex; }
        void SelectedIndex(int32_t value);
        void SetSelectedIndex(int32_t value) { SetProperty(m_selectedIndex, value, L"SelectedIndex"); }
        winrt::hstring Detail() const { return m_detail; }
        void SetDetail(winrt::hstring const& value) { SetProperty(m_detail, value, L"Detail"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> PassengerOptions() const { return m_passengerOptions; }
        int32_t PassengerIndex() const { return m_passengerIndex; }
        void PassengerIndex(int32_t value) { m_passengerIndex = value; }
        void SetPassengerIndex(int32_t value) { SetProperty(m_passengerIndex, value, L"PassengerIndex"); }
        winrt::hstring NewSeat() const { return m_newSeat; }
        void NewSeat(winrt::hstring const& value) { m_newSeat = value; }
        void SetNewSeat(winrt::hstring const& value) { SetProperty(m_newSeat, value, L"NewSeat"); }
        winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> NewDate() const { return m_newDate; }
        void NewDate(winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> const& value) { m_newDate = value; }
        void SetNewDate(winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> const& value) { SetProperty(m_newDate, value, L"NewDate"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> Alternatives() const { return m_alternatives; }
        int32_t AlternativeIndex() const { return m_alternativeIndex; }
        void AlternativeIndex(int32_t value) { m_alternativeIndex = value; }
        void SetAlternativeIndex(int32_t value) { SetProperty(m_alternativeIndex, value, L"AlternativeIndex"); }
        winrt::hstring Status() const { return m_status; }
        void SetStatus(winrt::hstring const& value) { SetProperty(m_status, value, L"Status"); }

        void Search();
        void CancelBooking();
        void CancelPassenger();
        void ChangeSeat();
        void FindFlights();
        void ChangeFlight();

    private:
        winrt::hstring m_query;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_results = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_selectedIndex = -1;
        winrt::hstring m_detail;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_passengerOptions = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_passengerIndex = -1;
        winrt::hstring m_newSeat;
        winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::DateTime> m_newDate{ nullptr };
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_alternatives = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_alternativeIndex = -1;
        winrt::hstring m_status;

        std::vector<BookingSummary> m_found;
        std::optional<BookingDetails> m_details;
        std::vector<int64_t> m_reservationIds;
        std::vector<FlightOffer> m_alternativeOffers;
        void RunSearch(int64_t keepBookingId);
        void LoadDetail(int64_t bookingId);
        void ClearDetail();
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct AgentBookingsViewModel : AgentBookingsViewModelT<AgentBookingsViewModel, implementation::AgentBookingsViewModel>
    {
    };
}

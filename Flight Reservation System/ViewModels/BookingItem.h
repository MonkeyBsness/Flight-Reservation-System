#pragma once

#include "BookingItem.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct BookingItem : BookingItemT<BookingItem>, BindableBase<BookingItem>
    {
        BookingItem();

        winrt::hstring Header() const { return m_header; }
        void SetHeader(winrt::hstring const& value) { SetProperty(m_header, value, L"Header"); }
        winrt::hstring FlightLine() const { return m_flightLine; }
        void SetFlightLine(winrt::hstring const& value) { SetProperty(m_flightLine, value, L"FlightLine"); }
        winrt::hstring TimeLine() const { return m_timeLine; }
        void SetTimeLine(winrt::hstring const& value) { SetProperty(m_timeLine, value, L"TimeLine"); }
        winrt::hstring PassengerLine() const { return m_passengerLine; }
        void SetPassengerLine(winrt::hstring const& value) { SetProperty(m_passengerLine, value, L"PassengerLine"); }
        winrt::hstring TotalLine() const { return m_totalLine; }
        void SetTotalLine(winrt::hstring const& value) { SetProperty(m_totalLine, value, L"TotalLine"); }
        winrt::hstring Message() const { return m_message; }
        void SetMessage(winrt::hstring const& value) { SetProperty(m_message, value, L"Message"); }
        winrt::Microsoft::UI::Xaml::Visibility ActionsVisibility() const { return m_actionsVisibility; }
        void SetActionsVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_actionsVisibility, value, L"ActionsVisibility"); }
        winrt::Microsoft::UI::Xaml::Visibility ConfirmVisibility() const { return m_confirmVisibility; }
        void SetConfirmVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_confirmVisibility, value, L"ConfirmVisibility"); }

        void Cancel();
        void ConfirmCancel();
        void KeepBooking();
        void RequestChange();

        void Init(BookingDetails const& details);

    private:
        winrt::hstring m_header;
        winrt::hstring m_flightLine;
        winrt::hstring m_timeLine;
        winrt::hstring m_passengerLine;
        winrt::hstring m_totalLine;
        winrt::hstring m_message;
        winrt::Microsoft::UI::Xaml::Visibility m_actionsVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;
        winrt::Microsoft::UI::Xaml::Visibility m_confirmVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;

        int64_t m_bookingId = 0;
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct BookingItem : BookingItemT<BookingItem, implementation::BookingItem>
    {
    };
}

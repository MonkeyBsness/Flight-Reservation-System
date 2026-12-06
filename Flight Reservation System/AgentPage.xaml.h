#pragma once

#include "AgentPage.g.h"

namespace winrt::Flight_Reservation_System::implementation
{
    struct AgentPage : AgentPageT<AgentPage>
    {
        AgentPage();

        winrt::Flight_Reservation_System::AgentMessagesViewModel Messages() const { return m_messages; }
        winrt::Flight_Reservation_System::AgentBookingsViewModel Bookings() const { return m_bookings; }
        winrt::Flight_Reservation_System::AgentCustomersViewModel Customers() const { return m_customers; }
        winrt::Flight_Reservation_System::AgentScheduleViewModel Schedule() const { return m_schedule; }
        winrt::Microsoft::UI::Xaml::Visibility AdminLinkVisibility() const { return m_adminLinkVisibility; }

        void OpenAdmin_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);

    private:
        winrt::Flight_Reservation_System::AgentMessagesViewModel m_messages{ nullptr };
        winrt::Flight_Reservation_System::AgentBookingsViewModel m_bookings{ nullptr };
        winrt::Flight_Reservation_System::AgentCustomersViewModel m_customers{ nullptr };
        winrt::Flight_Reservation_System::AgentScheduleViewModel m_schedule{ nullptr };
        winrt::Microsoft::UI::Xaml::Visibility m_adminLinkVisibility{ winrt::Microsoft::UI::Xaml::Visibility::Collapsed };
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct AgentPage : AgentPageT<AgentPage, implementation::AgentPage>
    {
    };
}

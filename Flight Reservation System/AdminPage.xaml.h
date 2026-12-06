#pragma once

#include "AdminPage.g.h"

namespace winrt::Flight_Reservation_System::implementation
{
    struct AdminPage : AdminPageT<AdminPage>
    {
        AdminPage();

        winrt::Flight_Reservation_System::AdminFlightsViewModel Flights() const { return m_flights; }
        winrt::Flight_Reservation_System::AdminCatalogViewModel Catalog() const { return m_catalog; }
        winrt::Flight_Reservation_System::AdminUsersViewModel Users() const { return m_users; }

        void OpenAgent_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);

    private:
        winrt::Flight_Reservation_System::AdminFlightsViewModel m_flights{ nullptr };
        winrt::Flight_Reservation_System::AdminCatalogViewModel m_catalog{ nullptr };
        winrt::Flight_Reservation_System::AdminUsersViewModel m_users{ nullptr };
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct AdminPage : AdminPageT<AdminPage, implementation::AdminPage>
    {
    };
}

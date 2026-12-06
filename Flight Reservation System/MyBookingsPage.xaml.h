#pragma once

#include "MyBookingsPage.g.h"

namespace winrt::Flight_Reservation_System::implementation
{
    struct MyBookingsPage : MyBookingsPageT<MyBookingsPage>
    {
        MyBookingsPage();

        winrt::Flight_Reservation_System::MyBookingsViewModel ViewModel() const { return m_viewModel; }

    private:
        winrt::Flight_Reservation_System::MyBookingsViewModel m_viewModel{ nullptr };
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct MyBookingsPage : MyBookingsPageT<MyBookingsPage, implementation::MyBookingsPage>
    {
    };
}

#pragma once

#include "AccountPage.g.h"

namespace winrt::Flight_Reservation_System::implementation
{
    struct AccountPage : AccountPageT<AccountPage>
    {
        AccountPage();

        winrt::Flight_Reservation_System::AccountViewModel ViewModel() const { return m_viewModel; }

    private:
        winrt::Flight_Reservation_System::AccountViewModel m_viewModel{ nullptr };
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct AccountPage : AccountPageT<AccountPage, implementation::AccountPage>
    {
    };
}

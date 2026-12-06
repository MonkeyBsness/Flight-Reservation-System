#pragma once

#include "AccountBar.g.h"

namespace winrt::Flight_Reservation_System::implementation
{
    struct AccountBar : AccountBarT<AccountBar>
    {
        AccountBar();

        winrt::Flight_Reservation_System::AccountBarViewModel ViewModel() const { return m_viewModel; }

    private:
        winrt::Flight_Reservation_System::AccountBarViewModel m_viewModel{ nullptr };
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct AccountBar : AccountBarT<AccountBar, implementation::AccountBar>
    {
    };
}

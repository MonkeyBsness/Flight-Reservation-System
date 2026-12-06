#pragma once

#include "LoginPage.g.h"

namespace winrt::Flight_Reservation_System::implementation
{
    struct LoginPage : LoginPageT<LoginPage>
    {
        LoginPage();

        winrt::Flight_Reservation_System::LoginViewModel ViewModel() const { return m_viewModel; }

    private:
        winrt::Flight_Reservation_System::LoginViewModel m_viewModel{ nullptr };
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct LoginPage : LoginPageT<LoginPage, implementation::LoginPage>
    {
    };
}

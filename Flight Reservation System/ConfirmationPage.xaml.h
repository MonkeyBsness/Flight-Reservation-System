#pragma once

#include "ConfirmationPage.g.h"

namespace winrt::Flight_Reservation_System::implementation
{
    struct ConfirmationPage : ConfirmationPageT<ConfirmationPage>
    {
        ConfirmationPage();

        winrt::Flight_Reservation_System::ConfirmationViewModel ViewModel() const { return m_viewModel; }

    private:
        winrt::Flight_Reservation_System::ConfirmationViewModel m_viewModel{ nullptr };
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct ConfirmationPage : ConfirmationPageT<ConfirmationPage, implementation::ConfirmationPage>
    {
    };
}

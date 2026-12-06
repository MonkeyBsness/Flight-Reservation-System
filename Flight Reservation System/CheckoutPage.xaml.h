#pragma once

#include "CheckoutPage.g.h"

namespace winrt::Flight_Reservation_System::implementation
{
    struct CheckoutPage : CheckoutPageT<CheckoutPage>
    {
        CheckoutPage();

        winrt::Flight_Reservation_System::CheckoutViewModel ViewModel() const { return m_viewModel; }

    private:
        winrt::Flight_Reservation_System::CheckoutViewModel m_viewModel{ nullptr };
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct CheckoutPage : CheckoutPageT<CheckoutPage, implementation::CheckoutPage>
    {
    };
}

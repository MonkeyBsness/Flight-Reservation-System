#pragma once

#include "SupportPage.g.h"

namespace winrt::Flight_Reservation_System::implementation
{
    struct SupportPage : SupportPageT<SupportPage>
    {
        SupportPage();

        winrt::Flight_Reservation_System::SupportViewModel ViewModel() const { return m_viewModel; }

    private:
        winrt::Flight_Reservation_System::SupportViewModel m_viewModel{ nullptr };
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct SupportPage : SupportPageT<SupportPage, implementation::SupportPage>
    {
    };
}

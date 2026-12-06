#pragma once

#include "ResultsPage.g.h"

namespace winrt::Flight_Reservation_System::implementation
{
    struct ResultsPage : ResultsPageT<ResultsPage>
    {
        ResultsPage();

        winrt::Flight_Reservation_System::ResultsViewModel ViewModel() const { return m_viewModel; }

    private:
        winrt::Flight_Reservation_System::ResultsViewModel m_viewModel{ nullptr };
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct ResultsPage : ResultsPageT<ResultsPage, implementation::ResultsPage>
    {
    };
}

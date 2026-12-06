#pragma once

#include "HomePage.g.h"

namespace winrt::Flight_Reservation_System::implementation
{
    struct HomePage : HomePageT<HomePage>
    {
        HomePage();

        winrt::Flight_Reservation_System::HomeViewModel ViewModel() const { return m_viewModel; }

        void Page_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);

    private:
        winrt::Flight_Reservation_System::HomeViewModel m_viewModel{ nullptr };
        bool m_popupShown{ false };
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct HomePage : HomePageT<HomePage, implementation::HomePage>
    {
    };
}

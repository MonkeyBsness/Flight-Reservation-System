#include "pch.h"
#include "MyBookingsPage.xaml.h"
#if __has_include("MyBookingsPage.g.cpp")
#include "MyBookingsPage.g.cpp"
#endif

#include "ViewModels/MyBookingsViewModel.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Flight_Reservation_System::implementation
{
    MyBookingsPage::MyBookingsPage()
    {
        m_viewModel = winrt::make<implementation::MyBookingsViewModel>();
    }
}

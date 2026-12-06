#include "pch.h"
#include "AccountBar.xaml.h"
#if __has_include("AccountBar.g.cpp")
#include "AccountBar.g.cpp"
#endif

#include "ViewModels/AccountBarViewModel.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Flight_Reservation_System::implementation
{
    AccountBar::AccountBar()
    {
        m_viewModel = winrt::make<implementation::AccountBarViewModel>();
    }
}

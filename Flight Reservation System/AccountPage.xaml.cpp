#include "pch.h"
#include "AccountPage.xaml.h"
#if __has_include("AccountPage.g.cpp")
#include "AccountPage.g.cpp"
#endif

#include "ViewModels/AccountViewModel.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Flight_Reservation_System::implementation
{
    AccountPage::AccountPage()
    {
        m_viewModel = winrt::make<implementation::AccountViewModel>();
    }
}

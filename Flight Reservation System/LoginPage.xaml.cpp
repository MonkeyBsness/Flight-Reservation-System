#include "pch.h"
#include "LoginPage.xaml.h"
#if __has_include("LoginPage.g.cpp")
#include "LoginPage.g.cpp"
#endif

#include "ViewModels/LoginViewModel.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Flight_Reservation_System::implementation
{
    LoginPage::LoginPage()
    {
        m_viewModel = winrt::make<implementation::LoginViewModel>();
    }
}

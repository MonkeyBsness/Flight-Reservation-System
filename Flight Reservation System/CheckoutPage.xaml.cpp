#include "pch.h"
#include "CheckoutPage.xaml.h"
#if __has_include("CheckoutPage.g.cpp")
#include "CheckoutPage.g.cpp"
#endif

#include "ViewModels/CheckoutViewModel.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Flight_Reservation_System::implementation
{
    CheckoutPage::CheckoutPage()
    {
        m_viewModel = winrt::make<implementation::CheckoutViewModel>();
    }
}

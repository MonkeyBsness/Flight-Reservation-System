#include "pch.h"
#include "ConfirmationPage.xaml.h"
#if __has_include("ConfirmationPage.g.cpp")
#include "ConfirmationPage.g.cpp"
#endif

#include "ViewModels/ConfirmationViewModel.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Flight_Reservation_System::implementation
{
    ConfirmationPage::ConfirmationPage()
    {
        m_viewModel = winrt::make<implementation::ConfirmationViewModel>();
    }
}

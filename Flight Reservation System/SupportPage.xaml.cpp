#include "pch.h"
#include "SupportPage.xaml.h"
#if __has_include("SupportPage.g.cpp")
#include "SupportPage.g.cpp"
#endif

#include "ViewModels/SupportViewModel.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Flight_Reservation_System::implementation
{
    SupportPage::SupportPage()
    {
        m_viewModel = winrt::make<implementation::SupportViewModel>();
    }
}

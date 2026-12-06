#include "pch.h"
#include "ResultsPage.xaml.h"
#if __has_include("ResultsPage.g.cpp")
#include "ResultsPage.g.cpp"
#endif

#include "ViewModels/ResultsViewModel.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Flight_Reservation_System::implementation
{
    ResultsPage::ResultsPage()
    {
        m_viewModel = winrt::make<implementation::ResultsViewModel>();
    }
}

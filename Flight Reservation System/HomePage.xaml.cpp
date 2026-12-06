#include "pch.h"
#include "HomePage.xaml.h"
#if __has_include("HomePage.g.cpp")
#include "HomePage.g.cpp"
#endif

#include "ViewModels/HomeViewModel.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Flight_Reservation_System::implementation
{
    HomePage::HomePage()
    {
        m_viewModel = winrt::make<implementation::HomeViewModel>();
    }

    void HomePage::Page_Loaded(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_popupShown || !m_viewModel.HasPopup()) return;
        m_popupShown = true;

        Controls::ContentDialog dialog;
        dialog.XamlRoot(XamlRoot());
        dialog.Title(winrt::box_value(m_viewModel.PopupTitle()));
        dialog.Content(winrt::box_value(m_viewModel.PopupText()));
        dialog.CloseButtonText(L"OK");
        dialog.ShowAsync();
    }
}

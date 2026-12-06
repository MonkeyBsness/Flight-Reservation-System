#include "pch.h"
#include "AdminPage.xaml.h"
#if __has_include("AdminPage.g.cpp")
#include "AdminPage.g.cpp"
#endif

#include "ViewModels/AdminFlightsViewModel.h"
#include "ViewModels/AdminCatalogViewModel.h"
#include "ViewModels/AdminUsersViewModel.h"
#include "ViewModels/NavigationService.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Flight_Reservation_System::implementation
{
    AdminPage::AdminPage()
    {
        m_flights = winrt::make<implementation::AdminFlightsViewModel>();
        m_catalog = winrt::make<implementation::AdminCatalogViewModel>();
        m_users = winrt::make<implementation::AdminUsersViewModel>();
    }

    void AdminPage::OpenAgent_Click(IInspectable const&, RoutedEventArgs const&)
    {
        NavigationService::Navigate(AppPage::Agent);
    }
}

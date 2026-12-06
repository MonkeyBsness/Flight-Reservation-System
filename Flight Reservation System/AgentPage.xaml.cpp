#include "pch.h"
#include "AgentPage.xaml.h"
#if __has_include("AgentPage.g.cpp")
#include "AgentPage.g.cpp"
#endif

#include "ViewModels/AgentMessagesViewModel.h"
#include "ViewModels/AgentBookingsViewModel.h"
#include "ViewModels/AgentCustomersViewModel.h"
#include "ViewModels/AgentScheduleViewModel.h"
#include "ViewModels/NavigationService.h"
#include "Common/AppHost.h"
#include "Services/Headers/UserSession.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Flight_Reservation_System::implementation
{
    AgentPage::AgentPage()
    {
        m_messages = winrt::make<implementation::AgentMessagesViewModel>();
        m_bookings = winrt::make<implementation::AgentBookingsViewModel>();
        m_customers = winrt::make<implementation::AgentCustomersViewModel>();
        m_schedule = winrt::make<implementation::AgentScheduleViewModel>();

        auto user = AppHost::Get<UserSession>()->CurrentUser();
        m_adminLinkVisibility = (user && user->role == UserRole::Admin) ? winrt::Microsoft::UI::Xaml::Visibility::Visible : winrt::Microsoft::UI::Xaml::Visibility::Collapsed;
    }

    void AgentPage::OpenAdmin_Click(IInspectable const&, RoutedEventArgs const&)
    {
        NavigationService::Navigate(AppPage::Admin);
    }
}

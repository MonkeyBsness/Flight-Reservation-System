#include "pch.h"
#include "AccountBarViewModel.h"
#if __has_include("AccountBarViewModel.g.cpp")
#include "AccountBarViewModel.g.cpp"
#endif

#include "AppState.h"
#include "NavigationService.h"
#include "../Services/Headers/UserSession.h"

namespace winrt::Flight_Reservation_System::implementation
{
    AccountBarViewModel::AccountBarViewModel()
    {
        auto user = AppHost::Get<UserSession>()->CurrentUser();
        bool signedIn = user.has_value();
        bool staff = signedIn && user->role != UserRole::Customer;

        if (signedIn)
        {
            std::string text = "Signed in as " + user->username;
            if (staff) text += " (" + ::ToString(user->role) + ")";
            m_userText = Ui::H(text);
        }
        m_signedInVisibility = Ui::Vis(signedIn);
        m_signedOutVisibility = Ui::Vis(!signedIn);
        m_customerVisibility = Ui::Vis(signedIn && !staff);
        m_staffVisibility = Ui::Vis(staff);
    }

    void AccountBarViewModel::GoHome() { NavigationService::Navigate(AppPage::Home); }

    void AccountBarViewModel::SignIn()
    {
        AppState::Get().continueToCheckout = false;
        NavigationService::Navigate(AppPage::Login);
    }

    void AccountBarViewModel::Register()
    {
        AppState::Get().continueToCheckout = false;
        NavigationService::Navigate(AppPage::Login);
    }

    void AccountBarViewModel::SignOut() { NavigationService::SignOut(); }
    void AccountBarViewModel::OpenAccount() { NavigationService::Navigate(AppPage::Account); }
    void AccountBarViewModel::OpenBookings() { NavigationService::Navigate(AppPage::MyBookings); }
    void AccountBarViewModel::OpenSupport() { NavigationService::Navigate(AppPage::Support); }

    void AccountBarViewModel::OpenConsole()
    {
        auto user = AppHost::Get<UserSession>()->CurrentUser();
        if (!user) return;
        NavigationService::Navigate(user->role == UserRole::Admin ? AppPage::Admin : AppPage::Agent);
    }
}

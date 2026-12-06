#include "pch.h"
#include "NavigationService.h"
#include "AppState.h"
#include "../Common/AppHost.h"
#include "../Services/Headers/AuthenticationService.h"
#include "../Services/Headers/UserSession.h"

#include <winrt/Windows.UI.Xaml.Interop.h>
#include <winrt/Flight_Reservation_System.h>

namespace
{
    // Intentionally leaked to avoid releasing the COM Frame after XAML shutdown.
    winrt::Microsoft::UI::Xaml::Controls::Frame& RootFrame()
    {
        struct FrameHolder
        {
            winrt::Microsoft::UI::Xaml::Controls::Frame frame{ nullptr };
        };
        static auto* holder = new FrameHolder{};
        return holder->frame;
    }
}

void NavigationService::Initialize(winrt::Microsoft::UI::Xaml::Controls::Frame const& frame)
{
    RootFrame() = frame;
}

void NavigationService::Navigate(AppPage page)
{
    auto& frame = RootFrame();
    if (!frame) return;

    namespace Views = winrt::Flight_Reservation_System;
    winrt::Windows::UI::Xaml::Interop::TypeName type;
    switch (page)
    {
    case AppPage::Home:         type = winrt::xaml_typename<Views::HomePage>(); break;
    case AppPage::Results:      type = winrt::xaml_typename<Views::ResultsPage>(); break;
    case AppPage::Checkout:     type = winrt::xaml_typename<Views::CheckoutPage>(); break;
    case AppPage::Confirmation: type = winrt::xaml_typename<Views::ConfirmationPage>(); break;
    case AppPage::MyBookings:   type = winrt::xaml_typename<Views::MyBookingsPage>(); break;
    case AppPage::Login:        type = winrt::xaml_typename<Views::LoginPage>(); break;
    case AppPage::Account:      type = winrt::xaml_typename<Views::AccountPage>(); break;
    case AppPage::Support:      type = winrt::xaml_typename<Views::SupportPage>(); break;
    case AppPage::Agent:        type = winrt::xaml_typename<Views::AgentPage>(); break;
    case AppPage::Admin:        type = winrt::xaml_typename<Views::AdminPage>(); break;
    }
    frame.Navigate(type);
    frame.BackStack().Clear();
}

void NavigationService::GoToCheckout()
{
    auto& state = AppState::Get();
    if (AppHost::Get<UserSession>()->IsSignedIn())
    {
        state.continueToCheckout = false;
        Navigate(AppPage::Checkout);
    }
    else
    {
        state.continueToCheckout = true;
        Navigate(AppPage::Login);
    }
}

void NavigationService::AfterSignIn(UserRole role)
{
    auto& state = AppState::Get();
    bool toCheckout = state.continueToCheckout && state.outbound.has_value();
    state.continueToCheckout = false;

    switch (role)
    {
    case UserRole::Admin: Navigate(AppPage::Admin); break;
    case UserRole::Agent: Navigate(AppPage::Agent); break;
    case UserRole::Customer: Navigate(toCheckout ? AppPage::Checkout : AppPage::Home); break;
    }
}

void NavigationService::SignOut()
{
    AppHost::Get<AuthenticationService>()->Logout();
    AppState::Get().ClearSelection();
    Navigate(AppPage::Home);
}

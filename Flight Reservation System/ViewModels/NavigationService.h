#pragma once

#include "../Models/Enums.h"

enum class AppPage
{
    Home,
    Results,
    Checkout,
    Confirmation,
    MyBookings,
    Login,
    Account,
    Support,
    Agent,
    Admin
};

// Centralized page navigation helper decoupling ViewModels from XAML Page types.
class NavigationService
{
public:
    static void Initialize(winrt::Microsoft::UI::Xaml::Controls::Frame const& frame);
    static void Navigate(AppPage page);

    // Navigates to Checkout if signed in, or to Login first and resumes checkout afterward.
    static void GoToCheckout();
    // Routes the user to the appropriate landing page based on role and pending checkout state.
    static void AfterSignIn(UserRole role);
    static void SignOut();
};

#pragma once

#include "AccountBarViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct AccountBarViewModel : AccountBarViewModelT<AccountBarViewModel>, BindableBase<AccountBarViewModel>
    {
        AccountBarViewModel();

        winrt::hstring UserText() const { return m_userText; }
        void SetUserText(winrt::hstring const& value) { SetProperty(m_userText, value, L"UserText"); }
        winrt::Microsoft::UI::Xaml::Visibility SignedInVisibility() const { return m_signedInVisibility; }
        void SetSignedInVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_signedInVisibility, value, L"SignedInVisibility"); }
        winrt::Microsoft::UI::Xaml::Visibility SignedOutVisibility() const { return m_signedOutVisibility; }
        void SetSignedOutVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_signedOutVisibility, value, L"SignedOutVisibility"); }
        winrt::Microsoft::UI::Xaml::Visibility CustomerVisibility() const { return m_customerVisibility; }
        void SetCustomerVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_customerVisibility, value, L"CustomerVisibility"); }
        winrt::Microsoft::UI::Xaml::Visibility StaffVisibility() const { return m_staffVisibility; }
        void SetStaffVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_staffVisibility, value, L"StaffVisibility"); }

        void GoHome();
        void SignIn();
        void Register();
        void SignOut();
        void OpenAccount();
        void OpenBookings();
        void OpenSupport();
        void OpenConsole();

    private:
        winrt::hstring m_userText;
        winrt::Microsoft::UI::Xaml::Visibility m_signedInVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;
        winrt::Microsoft::UI::Xaml::Visibility m_signedOutVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;
        winrt::Microsoft::UI::Xaml::Visibility m_customerVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;
        winrt::Microsoft::UI::Xaml::Visibility m_staffVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct AccountBarViewModel : AccountBarViewModelT<AccountBarViewModel, implementation::AccountBarViewModel>
    {
    };
}

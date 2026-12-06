#include "pch.h"
#include "LoginViewModel.h"
#if __has_include("LoginViewModel.g.cpp")
#include "LoginViewModel.g.cpp"
#endif

#include "AppState.h"
#include "NavigationService.h"
#include "../Services/Headers/AuthenticationService.h"

namespace winrt::Flight_Reservation_System::implementation
{
    LoginViewModel::LoginViewModel()
    {
        if (AppState::Get().continueToCheckout)
            m_notice = Ui::H("Please sign in or create an account to complete your booking.");
    }

    void LoginViewModel::SignIn()
    {
        SetSignInError(L"");
        UserInfo user;
        auto error = Ui::Try([&] {
            user = AppHost::Get<AuthenticationService>()->Login(Ui::S(m_username), Ui::S(m_password));
        });
        if (!error.empty())
        {
            SetSignInError(Ui::H(error));
            return;
        }
        NavigationService::AfterSignIn(user.role);
    }

    void LoginViewModel::CreateAccount()
    {
        SetRegisterError(L"");
        if (m_regPassword != m_regConfirm)
        {
            SetRegisterError(L"The passwords do not match.");
            return;
        }

        RegisterRequest request;
        request.username = Ui::S(m_regUsername);
        request.password = Ui::S(m_regPassword);
        request.firstName = Ui::S(m_firstName);
        request.lastName = Ui::S(m_lastName);
        request.email = Ui::S(m_email);
        request.phoneNumber = Ui::S(m_phone);

        UserInfo user;
        auto error = Ui::Try([&] { user = AppHost::Get<AuthenticationService>()->Register(request); });
        if (!error.empty())
        {
            SetRegisterError(Ui::H(error));
            return;
        }
        NavigationService::AfterSignIn(user.role);
    }
}

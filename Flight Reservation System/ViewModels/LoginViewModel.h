#pragma once

#include "LoginViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct LoginViewModel : LoginViewModelT<LoginViewModel>, BindableBase<LoginViewModel>
    {
        LoginViewModel();

        winrt::hstring Notice() const { return m_notice; }
        void SetNotice(winrt::hstring const& value) { SetProperty(m_notice, value, L"Notice"); }
        winrt::hstring Username() const { return m_username; }
        void Username(winrt::hstring const& value) { m_username = value; }
        void SetUsername(winrt::hstring const& value) { SetProperty(m_username, value, L"Username"); }
        winrt::hstring Password() const { return m_password; }
        void Password(winrt::hstring const& value) { m_password = value; }
        void SetPassword(winrt::hstring const& value) { SetProperty(m_password, value, L"Password"); }
        winrt::hstring SignInError() const { return m_signInError; }
        void SetSignInError(winrt::hstring const& value) { SetProperty(m_signInError, value, L"SignInError"); }
        winrt::hstring RegUsername() const { return m_regUsername; }
        void RegUsername(winrt::hstring const& value) { m_regUsername = value; }
        void SetRegUsername(winrt::hstring const& value) { SetProperty(m_regUsername, value, L"RegUsername"); }
        winrt::hstring RegPassword() const { return m_regPassword; }
        void RegPassword(winrt::hstring const& value) { m_regPassword = value; }
        void SetRegPassword(winrt::hstring const& value) { SetProperty(m_regPassword, value, L"RegPassword"); }
        winrt::hstring RegConfirm() const { return m_regConfirm; }
        void RegConfirm(winrt::hstring const& value) { m_regConfirm = value; }
        void SetRegConfirm(winrt::hstring const& value) { SetProperty(m_regConfirm, value, L"RegConfirm"); }
        winrt::hstring FirstName() const { return m_firstName; }
        void FirstName(winrt::hstring const& value) { m_firstName = value; }
        void SetFirstName(winrt::hstring const& value) { SetProperty(m_firstName, value, L"FirstName"); }
        winrt::hstring LastName() const { return m_lastName; }
        void LastName(winrt::hstring const& value) { m_lastName = value; }
        void SetLastName(winrt::hstring const& value) { SetProperty(m_lastName, value, L"LastName"); }
        winrt::hstring Email() const { return m_email; }
        void Email(winrt::hstring const& value) { m_email = value; }
        void SetEmail(winrt::hstring const& value) { SetProperty(m_email, value, L"Email"); }
        winrt::hstring Phone() const { return m_phone; }
        void Phone(winrt::hstring const& value) { m_phone = value; }
        void SetPhone(winrt::hstring const& value) { SetProperty(m_phone, value, L"Phone"); }
        winrt::hstring RegisterError() const { return m_registerError; }
        void SetRegisterError(winrt::hstring const& value) { SetProperty(m_registerError, value, L"RegisterError"); }

        void SignIn();
        void CreateAccount();

    private:
        winrt::hstring m_notice;
        winrt::hstring m_username;
        winrt::hstring m_password;
        winrt::hstring m_signInError;
        winrt::hstring m_regUsername;
        winrt::hstring m_regPassword;
        winrt::hstring m_regConfirm;
        winrt::hstring m_firstName;
        winrt::hstring m_lastName;
        winrt::hstring m_email;
        winrt::hstring m_phone;
        winrt::hstring m_registerError;
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct LoginViewModel : LoginViewModelT<LoginViewModel, implementation::LoginViewModel>
    {
    };
}

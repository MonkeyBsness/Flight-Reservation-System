#pragma once

#include "AccountViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct AccountViewModel : AccountViewModelT<AccountViewModel>, BindableBase<AccountViewModel>
    {
        AccountViewModel();

        winrt::hstring Username() const { return m_username; }
        void SetUsername(winrt::hstring const& value) { SetProperty(m_username, value, L"Username"); }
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
        winrt::hstring ProfileMessage() const { return m_profileMessage; }
        void SetProfileMessage(winrt::hstring const& value) { SetProperty(m_profileMessage, value, L"ProfileMessage"); }
        winrt::hstring CurrentPassword() const { return m_currentPassword; }
        void CurrentPassword(winrt::hstring const& value) { m_currentPassword = value; }
        void SetCurrentPassword(winrt::hstring const& value) { SetProperty(m_currentPassword, value, L"CurrentPassword"); }
        winrt::hstring NewPassword() const { return m_newPassword; }
        void NewPassword(winrt::hstring const& value) { m_newPassword = value; }
        void SetNewPassword(winrt::hstring const& value) { SetProperty(m_newPassword, value, L"NewPassword"); }
        winrt::hstring ConfirmPassword() const { return m_confirmPassword; }
        void ConfirmPassword(winrt::hstring const& value) { m_confirmPassword = value; }
        void SetConfirmPassword(winrt::hstring const& value) { SetProperty(m_confirmPassword, value, L"ConfirmPassword"); }
        winrt::hstring PasswordMessage() const { return m_passwordMessage; }
        void SetPasswordMessage(winrt::hstring const& value) { SetProperty(m_passwordMessage, value, L"PasswordMessage"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> SavedPassengers() const { return m_savedPassengers; }
        int32_t SelectedPassengerIndex() const { return m_selectedPassengerIndex; }
        void SelectedPassengerIndex(int32_t value);
        void SetSelectedPassengerIndex(int32_t value) { SetProperty(m_selectedPassengerIndex, value, L"SelectedPassengerIndex"); }
        winrt::hstring PassengerFormTitle() const { return m_passengerFormTitle; }
        void SetPassengerFormTitle(winrt::hstring const& value) { SetProperty(m_passengerFormTitle, value, L"PassengerFormTitle"); }
        winrt::hstring PFirstName() const { return m_pFirstName; }
        void PFirstName(winrt::hstring const& value) { m_pFirstName = value; }
        void SetPFirstName(winrt::hstring const& value) { SetProperty(m_pFirstName, value, L"PFirstName"); }
        winrt::hstring PLastName() const { return m_pLastName; }
        void PLastName(winrt::hstring const& value) { m_pLastName = value; }
        void SetPLastName(winrt::hstring const& value) { SetProperty(m_pLastName, value, L"PLastName"); }
        winrt::hstring PEmail() const { return m_pEmail; }
        void PEmail(winrt::hstring const& value) { m_pEmail = value; }
        void SetPEmail(winrt::hstring const& value) { SetProperty(m_pEmail, value, L"PEmail"); }
        winrt::hstring PPhone() const { return m_pPhone; }
        void PPhone(winrt::hstring const& value) { m_pPhone = value; }
        void SetPPhone(winrt::hstring const& value) { SetProperty(m_pPhone, value, L"PPhone"); }
        winrt::hstring PassengerMessage() const { return m_passengerMessage; }
        void SetPassengerMessage(winrt::hstring const& value) { SetProperty(m_passengerMessage, value, L"PassengerMessage"); }

        void SaveProfile();
        void ChangePassword();
        void NewPassenger();
        void SavePassenger();
        void DeletePassenger();

    private:
        winrt::hstring m_username;
        winrt::hstring m_firstName;
        winrt::hstring m_lastName;
        winrt::hstring m_email;
        winrt::hstring m_phone;
        winrt::hstring m_profileMessage;
        winrt::hstring m_currentPassword;
        winrt::hstring m_newPassword;
        winrt::hstring m_confirmPassword;
        winrt::hstring m_passwordMessage;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_savedPassengers = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_selectedPassengerIndex = -1;
        winrt::hstring m_passengerFormTitle;
        winrt::hstring m_pFirstName;
        winrt::hstring m_pLastName;
        winrt::hstring m_pEmail;
        winrt::hstring m_pPhone;
        winrt::hstring m_passengerMessage;

        std::vector<Customer> m_saved;
        void LoadPassengers(std::string const& prefix = "");
        void ClearPassengerForm();
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct AccountViewModel : AccountViewModelT<AccountViewModel, implementation::AccountViewModel>
    {
    };
}

#pragma once

#include "AdminUsersViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct AdminUsersViewModel : AdminUsersViewModelT<AdminUsersViewModel>, BindableBase<AdminUsersViewModel>
    {
        AdminUsersViewModel();

        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> Items() const { return m_items; }
        int32_t SelectedIndex() const { return m_selectedIndex; }
        void SelectedIndex(int32_t value);
        void SetSelectedIndex(int32_t value) { SetProperty(m_selectedIndex, value, L"SelectedIndex"); }
        int32_t RoleIndex() const { return m_roleIndex; }
        void RoleIndex(int32_t value) { m_roleIndex = value; }
        void SetRoleIndex(int32_t value) { SetProperty(m_roleIndex, value, L"RoleIndex"); }
        winrt::hstring Username() const { return m_username; }
        void Username(winrt::hstring const& value) { m_username = value; }
        void SetUsername(winrt::hstring const& value) { SetProperty(m_username, value, L"Username"); }
        winrt::hstring Password() const { return m_password; }
        void Password(winrt::hstring const& value) { m_password = value; }
        void SetPassword(winrt::hstring const& value) { SetProperty(m_password, value, L"Password"); }
        winrt::hstring FirstName() const { return m_firstName; }
        void FirstName(winrt::hstring const& value) { m_firstName = value; }
        void SetFirstName(winrt::hstring const& value) { SetProperty(m_firstName, value, L"FirstName"); }
        winrt::hstring LastName() const { return m_lastName; }
        void LastName(winrt::hstring const& value) { m_lastName = value; }
        void SetLastName(winrt::hstring const& value) { SetProperty(m_lastName, value, L"LastName"); }
        winrt::hstring Email() const { return m_email; }
        void Email(winrt::hstring const& value) { m_email = value; }
        void SetEmail(winrt::hstring const& value) { SetProperty(m_email, value, L"Email"); }
        winrt::hstring Status() const { return m_status; }
        void SetStatus(winrt::hstring const& value) { SetProperty(m_status, value, L"Status"); }

        void Refresh();
        void CreateUser();
        void ApplyRole();
        void ToggleActive();

    private:
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_items = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_selectedIndex = -1;
        int32_t m_roleIndex = 0;
        winrt::hstring m_username;
        winrt::hstring m_password;
        winrt::hstring m_firstName;
        winrt::hstring m_lastName;
        winrt::hstring m_email;
        winrt::hstring m_status;

        std::vector<UserInfo> m_users;
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct AdminUsersViewModel : AdminUsersViewModelT<AdminUsersViewModel, implementation::AdminUsersViewModel>
    {
    };
}

#include "pch.h"
#include "AdminUsersViewModel.h"
#if __has_include("AdminUsersViewModel.g.cpp")
#include "AdminUsersViewModel.g.cpp"
#endif

#include "../Services/Headers/AuthenticationService.h"

namespace winrt::Flight_Reservation_System::implementation
{
    AdminUsersViewModel::AdminUsersViewModel()
    {
        m_roleIndex = static_cast<int32_t>(UserRole::Agent);
        Refresh();
    }

    void AdminUsersViewModel::Refresh()
    {
        std::vector<UserInfo> list;
        auto error = Ui::Try([&] { list = AppHost::Get<AuthenticationService>()->GetAllUsers(); });
        m_users = list;

        std::vector<std::string> rows;
        for (auto const& u : m_users)
            rows.push_back(Ui::Pad(u.username, 16) + Ui::Pad(::ToString(u.role), 15) +
                           Ui::Pad(u.isActive ? "active" : "DISABLED", 10) + "created " +
                           TimeUtil::FormatTimestamp(u.createdAt));
        SetSelectedIndex(-1);
        Ui::Fill(m_items, rows);
        if (!error.empty()) SetStatus(Ui::H(error));
    }

    void AdminUsersViewModel::SelectedIndex(int32_t value)
    {
        if (value == m_selectedIndex) return;
        m_selectedIndex = value;
        if (value >= 0 && value < static_cast<int32_t>(m_users.size()))
            SetRoleIndex(static_cast<int32_t>(m_users[value].role));
    }

    void AdminUsersViewModel::CreateUser()
    {
        if (m_roleIndex < 0 || m_roleIndex > 2) { SetStatus(L"Choose a role."); return; }
        RegisterRequest request;
        request.username = Ui::S(m_username);
        request.password = Ui::S(m_password);
        request.firstName = Ui::S(m_firstName);
        request.lastName = Ui::S(m_lastName);
        request.email = Ui::S(m_email);
        auto role = static_cast<UserRole>(m_roleIndex);

        UserInfo created;
        auto error = Ui::Try([&] { created = AppHost::Get<AuthenticationService>()->CreateUser(request, role); });
        if (!error.empty()) { SetStatus(Ui::H(error)); return; }
        SetUsername(L"");
        SetPassword(L"");
        SetFirstName(L"");
        SetLastName(L"");
        SetEmail(L"");
        Refresh();
        SetStatus(Ui::H("Created " + ::ToString(created.role) + " account \"" + created.username + "\"."));
    }

    void AdminUsersViewModel::ApplyRole()
    {
        if (m_selectedIndex < 0 || m_selectedIndex >= static_cast<int32_t>(m_users.size()))
        {
            SetStatus(L"Select a user first.");
            return;
        }
        if (m_roleIndex < 0 || m_roleIndex > 2) { SetStatus(L"Choose a role."); return; }
        auto user = m_users[m_selectedIndex];
        auto role = static_cast<UserRole>(m_roleIndex);
        auto error = Ui::Try([&] { AppHost::Get<AuthenticationService>()->SetUserRole(user.id, role); });
        Refresh();
        SetStatus(Ui::H(error.empty() ? user.username + " is now " + ::ToString(role) + "." : error));
    }

    void AdminUsersViewModel::ToggleActive()
    {
        if (m_selectedIndex < 0 || m_selectedIndex >= static_cast<int32_t>(m_users.size()))
        {
            SetStatus(L"Select a user first.");
            return;
        }
        auto user = m_users[m_selectedIndex];
        auto error = Ui::Try([&] { AppHost::Get<AuthenticationService>()->SetUserActive(user.id, !user.isActive); });
        Refresh();
        SetStatus(Ui::H(error.empty() ? user.username + (user.isActive ? " disabled." : " enabled.") : error));
    }
}

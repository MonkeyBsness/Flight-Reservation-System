#include "pch.h"
#include "AccountViewModel.h"
#if __has_include("AccountViewModel.g.cpp")
#include "AccountViewModel.g.cpp"
#endif

#include "../Services/Headers/AuthenticationService.h"
#include "../Services/Headers/CustomerService.h"
#include "../Services/Headers/UserSession.h"

namespace winrt::Flight_Reservation_System::implementation
{
    AccountViewModel::AccountViewModel()
    {
        auto user = AppHost::Get<UserSession>()->CurrentUser();
        if (!user)
        {
            m_profileMessage = Ui::H("Please sign in.");
            return;
        }
        m_username = Ui::H(user->username);

        Customer me;
        auto error = Ui::Try([&] { me = AppHost::Get<CustomerService>()->GetMyProfile(); });
        if (error.empty())
        {
            m_firstName = Ui::H(me.firstName);
            m_lastName = Ui::H(me.lastName);
            m_email = Ui::H(me.email);
            m_phone = Ui::H(me.phoneNumber);
        }
        else
        {
            m_profileMessage = Ui::H(error);
        }

        m_passengerFormTitle = Ui::H("Add a frequent passenger");
        LoadPassengers();
    }

    void AccountViewModel::SaveProfile()
    {
        Customer saved;
        auto error = Ui::Try([&] {
            auto customers = AppHost::Get<CustomerService>();
            auto profile = customers->GetMyProfile();
            profile.firstName = Ui::S(m_firstName);
            profile.lastName = Ui::S(m_lastName);
            profile.email = Ui::Trim(Ui::S(m_email));
            profile.phoneNumber = Ui::S(m_phone);
            if (profile.email.empty()) throw ValidationError("Email is required.");
            saved = customers->UpdateMyProfile(profile);
        });
        if (!error.empty())
        {
            SetProfileMessage(Ui::H(error));
            return;
        }
        SetFirstName(Ui::H(saved.firstName));
        SetLastName(Ui::H(saved.lastName));
        SetEmail(Ui::H(saved.email));
        SetPhone(Ui::H(saved.phoneNumber));
        SetProfileMessage(L"Profile saved.");
    }

    void AccountViewModel::ChangePassword()
    {
        if (m_newPassword != m_confirmPassword)
        {
            SetPasswordMessage(L"The new passwords do not match.");
            return;
        }
        auto error = Ui::Try([&] {
            AppHost::Get<AuthenticationService>()->ChangePassword(Ui::S(m_currentPassword), Ui::S(m_newPassword));
        });
        if (!error.empty())
        {
            SetPasswordMessage(Ui::H(error));
            return;
        }
        SetCurrentPassword(L"");
        SetNewPassword(L"");
        SetConfirmPassword(L"");
        SetPasswordMessage(L"Password changed.");
    }

    void AccountViewModel::LoadPassengers(std::string const& prefix)
    {
        std::vector<Customer> list;
        auto error = Ui::Try([&] { list = AppHost::Get<CustomerService>()->GetSavedPassengers(); });
        m_saved = list;

        std::vector<std::string> rows;
        for (auto const& c : m_saved)
        {
            std::string row = c.FullName();
            if (!c.email.empty()) row += "  ·  " + c.email;
            if (!c.phoneNumber.empty()) row += "  ·  " + c.phoneNumber;
            rows.push_back(row);
        }
        SetSelectedPassengerIndex(-1);
        Ui::Fill(m_savedPassengers, rows);

        std::string message = prefix + std::to_string(m_saved.size() + 1) + " of " +
                              std::to_string(kMaxFrequentPassengers) + " frequent passengers (including you).";
        if (!error.empty()) message = error;
        SetPassengerMessage(Ui::H(message));
    }

    void AccountViewModel::ClearPassengerForm()
    {
        SetPFirstName(L"");
        SetPLastName(L"");
        SetPEmail(L"");
        SetPPhone(L"");
        SetPassengerFormTitle(L"Add a frequent passenger");
    }

    void AccountViewModel::SelectedPassengerIndex(int32_t value)
    {
        if (value == m_selectedPassengerIndex) return;
        m_selectedPassengerIndex = value;
        if (value < 0 || value >= static_cast<int32_t>(m_saved.size())) return;

        auto const& c = m_saved[value];
        SetPFirstName(Ui::H(c.firstName));
        SetPLastName(Ui::H(c.lastName));
        SetPEmail(Ui::H(c.email));
        SetPPhone(Ui::H(c.phoneNumber));
        SetPassengerFormTitle(Ui::H("Edit " + c.FullName()));
    }

    void AccountViewModel::NewPassenger()
    {
        SetSelectedPassengerIndex(-1);
        ClearPassengerForm();
    }

    void AccountViewModel::SavePassenger()
    {
        int32_t index = m_selectedPassengerIndex;
        bool editing = index >= 0 && index < static_cast<int32_t>(m_saved.size());
        Customer c = editing ? m_saved[index] : Customer{};
        c.firstName = Ui::S(m_pFirstName);
        c.lastName = Ui::S(m_pLastName);
        c.email = Ui::S(m_pEmail);
        c.phoneNumber = Ui::S(m_pPhone);

        auto error = Ui::Try([&] {
            auto customers = AppHost::Get<CustomerService>();
            if (editing) customers->UpdateSavedPassenger(c);
            else customers->AddSavedPassenger(c);
        });
        if (!error.empty())
        {
            SetPassengerMessage(Ui::H(error));
            return;
        }
        LoadPassengers(editing ? "Passenger updated. " : "Passenger added. ");
        ClearPassengerForm();
    }

    void AccountViewModel::DeletePassenger()
    {
        int32_t index = m_selectedPassengerIndex;
        if (index < 0 || index >= static_cast<int32_t>(m_saved.size()))
        {
            SetPassengerMessage(L"Select a saved passenger to delete. (Your own profile cannot be deleted.)");
            return;
        }
        int64_t id = m_saved[index].id;
        auto error = Ui::Try([&] { AppHost::Get<CustomerService>()->RemoveSavedPassenger(id); });
        if (!error.empty())
        {
            SetPassengerMessage(Ui::H(error));
            return;
        }
        LoadPassengers("Passenger removed. ");
        ClearPassengerForm();
    }
}

#include "pch.h"
#include "AgentCustomersViewModel.h"
#if __has_include("AgentCustomersViewModel.g.cpp")
#include "AgentCustomersViewModel.g.cpp"
#endif

#include "../Services/Headers/BookingService.h"
#include "../Services/Headers/CustomerService.h"

namespace winrt::Flight_Reservation_System::implementation
{
    AgentCustomersViewModel::AgentCustomersViewModel()
    {
        m_formTitle = Ui::H("New customer");
        RunSearch(0);
    }

    void AgentCustomersViewModel::RunSearch(int64_t keepCustomerId)
    {
        std::vector<Customer> list;
        auto error = Ui::Try([&] { list = AppHost::Get<CustomerService>()->SearchCustomers(Ui::S(m_query)); });
        m_found = list;

        std::vector<std::string> rows;
        for (auto const& c : m_found)
            rows.push_back(Ui::Pad("#" + std::to_string(c.id), 6) + Ui::Pad(c.FullName(), 24) +
                           Ui::Pad(c.email, 28) + c.phoneNumber);

        SetSelectedIndex(-1);
        Ui::Fill(m_results, rows);
        for (size_t i = 0; i < m_found.size(); ++i)
        {
            if (keepCustomerId != 0 && m_found[i].id == keepCustomerId)
            {
                SelectedIndex(static_cast<int32_t>(i));
                Raise(L"SelectedIndex");
            }
        }
        if (!error.empty()) SetStatus(Ui::H(error));
        else SetStatus(Ui::H(std::to_string(m_found.size()) + " customer(s) found."));
    }

    void AgentCustomersViewModel::SelectedIndex(int32_t value)
    {
        if (value == m_selectedIndex) return;
        m_selectedIndex = value;
        if (value < 0 || value >= static_cast<int32_t>(m_found.size())) return;

        auto const& c = m_found[value];
        SetFormTitle(Ui::H("Edit customer #" + std::to_string(c.id)));
        SetFirstName(Ui::H(c.firstName));
        SetLastName(Ui::H(c.lastName));
        SetEmail(Ui::H(c.email));
        SetPhone(Ui::H(c.phoneNumber));

        std::vector<BookingSummary> bookings;
        auto error = Ui::Try([&] { bookings = AppHost::Get<BookingService>()->GetBookingsForCustomer(c.id); });
        std::string text;
        for (auto const& b : bookings)
            text += b.confirmationCode + "  " + Ui::Pad(::ToString(b.status), 16) + b.flight.flightNumber + "  " +
                    b.flight.from.code + "->" + b.flight.to.code + "  " + DateUtil::Format(b.flight.departureDate) + "\n";
        if (!error.empty()) text = error;
        else if (text.empty()) text = "No bookings.";
        SetBookingsText(Ui::H(text));
    }

    void AgentCustomersViewModel::Search()
    {
        RunSearch(0);
    }

    void AgentCustomersViewModel::NewCustomer()
    {
        SetSelectedIndex(-1);
        SetFormTitle(L"New customer");
        SetFirstName(L"");
        SetLastName(L"");
        SetEmail(L"");
        SetPhone(L"");
        SetBookingsText(L"");
    }

    void AgentCustomersViewModel::Save()
    {
        bool editing = m_selectedIndex >= 0 && m_selectedIndex < static_cast<int32_t>(m_found.size());
        Customer c = editing ? m_found[m_selectedIndex] : Customer{};
        c.firstName = Ui::S(m_firstName);
        c.lastName = Ui::S(m_lastName);
        c.email = Ui::S(m_email);
        c.phoneNumber = Ui::S(m_phone);

        Customer saved;
        auto error = Ui::Try([&] {
            auto customers = AppHost::Get<CustomerService>();
            saved = editing ? customers->UpdateCustomer(c) : customers->CreateCustomer(c);
        });
        if (!error.empty())
        {
            SetStatus(Ui::H(error));
            return;
        }
        RunSearch(saved.id);
        SetStatus(Ui::H(editing ? "Customer updated." : "Customer created."));
    }
}

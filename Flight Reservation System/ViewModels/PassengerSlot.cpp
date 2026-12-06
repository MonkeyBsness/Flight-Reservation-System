#include "pch.h"
#include "PassengerSlot.h"
#if __has_include("PassengerSlot.g.cpp")
#include "PassengerSlot.g.cpp"
#endif

namespace winrt::Flight_Reservation_System::implementation
{
    PassengerSlot::PassengerSlot() = default;

    void PassengerSlot::Init(int number, std::vector<Customer> const& frequent, int defaultOption, bool canSave)
    {
        m_number = number;
        SetTitle(Ui::H(Label()));

        m_optionIds.clear();
        m_options.Clear();
        for (auto const& c : frequent)
        {
            m_optionIds.push_back(c.id);
            m_options.Append(Ui::Box(c.FullName()));
        }
        m_optionIds.push_back(0);
        m_options.Append(Ui::Box("New passenger"));

        int count = static_cast<int>(m_optionIds.size());
        if (defaultOption < 0 || defaultOption >= count) defaultOption = count - 1;
        SetSelectedOption(defaultOption);
        SetFormVisibility(Ui::Vis(m_optionIds[defaultOption] == 0));
        SetSaveVisibility(Ui::Vis(canSave));
    }

    void PassengerSlot::SelectedOption(int32_t value)
    {
        if (value < 0 || value >= static_cast<int32_t>(m_optionIds.size())) return;
        m_selectedOption = value;
        SetFormVisibility(Ui::Vis(m_optionIds[value] == 0));
    }

    std::string PassengerSlot::Label() const { return "Passenger " + std::to_string(m_number); }

    int64_t PassengerSlot::ChosenCustomerId() const
    {
        if (m_selectedOption < 0 || m_selectedOption >= static_cast<int32_t>(m_optionIds.size())) return 0;
        return m_optionIds[m_selectedOption];
    }

    Customer PassengerSlot::FormCustomer() const
    {
        Customer c;
        c.firstName = Ui::Trim(Ui::S(m_firstName));
        c.lastName = Ui::Trim(Ui::S(m_lastName));
        c.email = Ui::Trim(Ui::S(m_email));
        c.phoneNumber = Ui::Trim(Ui::S(m_phone));
        return c;
    }

    std::string PassengerSlot::Signature() const
    {
        auto c = FormCustomer();
        return c.firstName + "\n" + c.lastName + "\n" + c.email + "\n" + c.phoneNumber + "\n" +
               (m_saveAsFrequent ? "1" : "0");
    }

    int64_t PassengerSlot::CreatedCustomerId() const
    {
        return (m_createdId != 0 && m_createdSignature == Signature()) ? m_createdId : 0;
    }

    void PassengerSlot::RememberCreated(int64_t customerId)
    {
        m_createdId = customerId;
        m_createdSignature = Signature();
    }
}

#pragma once

#include "AgentCustomersViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct AgentCustomersViewModel : AgentCustomersViewModelT<AgentCustomersViewModel>, BindableBase<AgentCustomersViewModel>
    {
        AgentCustomersViewModel();

        winrt::hstring Query() const { return m_query; }
        void Query(winrt::hstring const& value) { m_query = value; }
        void SetQuery(winrt::hstring const& value) { SetProperty(m_query, value, L"Query"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> Results() const { return m_results; }
        int32_t SelectedIndex() const { return m_selectedIndex; }
        void SelectedIndex(int32_t value);
        void SetSelectedIndex(int32_t value) { SetProperty(m_selectedIndex, value, L"SelectedIndex"); }
        winrt::hstring FormTitle() const { return m_formTitle; }
        void SetFormTitle(winrt::hstring const& value) { SetProperty(m_formTitle, value, L"FormTitle"); }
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
        winrt::hstring BookingsText() const { return m_bookingsText; }
        void SetBookingsText(winrt::hstring const& value) { SetProperty(m_bookingsText, value, L"BookingsText"); }
        winrt::hstring Status() const { return m_status; }
        void SetStatus(winrt::hstring const& value) { SetProperty(m_status, value, L"Status"); }

        void Search();
        void NewCustomer();
        void Save();

    private:
        winrt::hstring m_query;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_results = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_selectedIndex = -1;
        winrt::hstring m_formTitle;
        winrt::hstring m_firstName;
        winrt::hstring m_lastName;
        winrt::hstring m_email;
        winrt::hstring m_phone;
        winrt::hstring m_bookingsText;
        winrt::hstring m_status;

        std::vector<Customer> m_found;
        void RunSearch(int64_t keepCustomerId);
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct AgentCustomersViewModel : AgentCustomersViewModelT<AgentCustomersViewModel, implementation::AgentCustomersViewModel>
    {
    };
}

#pragma once

#include "PassengerSlot.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct PassengerSlot : PassengerSlotT<PassengerSlot>, BindableBase<PassengerSlot>
    {
        PassengerSlot();

        winrt::hstring Title() const { return m_title; }
        void SetTitle(winrt::hstring const& value) { SetProperty(m_title, value, L"Title"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> Options() const { return m_options; }
        int32_t SelectedOption() const { return m_selectedOption; }
        void SelectedOption(int32_t value);
        void SetSelectedOption(int32_t value) { SetProperty(m_selectedOption, value, L"SelectedOption"); }
        winrt::Microsoft::UI::Xaml::Visibility FormVisibility() const { return m_formVisibility; }
        void SetFormVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_formVisibility, value, L"FormVisibility"); }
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
        winrt::Windows::Foundation::IReference<bool> SaveAsFrequent() const { return Ui::BoolRef(m_saveAsFrequent); }
        void SaveAsFrequent(winrt::Windows::Foundation::IReference<bool> const& value) { m_saveAsFrequent = Ui::FromBoolRef(value); }
        void SetSaveAsFrequent(bool value) { SetProperty(m_saveAsFrequent, value, L"SaveAsFrequent"); }
        winrt::Microsoft::UI::Xaml::Visibility SaveVisibility() const { return m_saveVisibility; }
        void SetSaveVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_saveVisibility, value, L"SaveVisibility"); }

        void Init(int number, std::vector<Customer> const& frequent, int defaultOption, bool canSave);
        std::string Label() const;
        int64_t ChosenCustomerId() const;
        bool IsNewPassenger() const { return ChosenCustomerId() == 0; }
        Customer FormCustomer() const;
        bool WantsSave() const { return m_saveAsFrequent; }
        int64_t CreatedCustomerId() const;
        void RememberCreated(int64_t customerId);

    private:
        winrt::hstring m_title;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_options = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_selectedOption = 0;
        winrt::Microsoft::UI::Xaml::Visibility m_formVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;
        winrt::hstring m_firstName;
        winrt::hstring m_lastName;
        winrt::hstring m_email;
        winrt::hstring m_phone;
        bool m_saveAsFrequent = false;
        winrt::Microsoft::UI::Xaml::Visibility m_saveVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;

        std::vector<int64_t> m_optionIds;
        int m_number = 0;
        int64_t m_createdId = 0;
        std::string m_createdSignature;
        std::string Signature() const;
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct PassengerSlot : PassengerSlotT<PassengerSlot, implementation::PassengerSlot>
    {
    };
}

#pragma once

#include "CheckoutViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct CheckoutViewModel : CheckoutViewModelT<CheckoutViewModel>, BindableBase<CheckoutViewModel>
    {
        CheckoutViewModel();

        winrt::hstring FlightText() const { return m_flightText; }
        void SetFlightText(winrt::hstring const& value) { SetProperty(m_flightText, value, L"FlightText"); }
        winrt::hstring PriceText() const { return m_priceText; }
        void SetPriceText(winrt::hstring const& value) { SetProperty(m_priceText, value, L"PriceText"); }
        winrt::hstring FrequentHint() const { return m_frequentHint; }
        void SetFrequentHint(winrt::hstring const& value) { SetProperty(m_frequentHint, value, L"FrequentHint"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> Passengers() const { return m_passengers; }
        int32_t PaymentMethodIndex() const { return m_paymentMethodIndex; }
        void PaymentMethodIndex(int32_t value) { m_paymentMethodIndex = value; }
        void SetPaymentMethodIndex(int32_t value) { SetProperty(m_paymentMethodIndex, value, L"PaymentMethodIndex"); }
        winrt::hstring CardHolder() const { return m_cardHolder; }
        void CardHolder(winrt::hstring const& value) { m_cardHolder = value; }
        void SetCardHolder(winrt::hstring const& value) { SetProperty(m_cardHolder, value, L"CardHolder"); }
        winrt::hstring CardNumber() const { return m_cardNumber; }
        void CardNumber(winrt::hstring const& value) { m_cardNumber = value; }
        void SetCardNumber(winrt::hstring const& value) { SetProperty(m_cardNumber, value, L"CardNumber"); }
        winrt::hstring Expiry() const { return m_expiry; }
        void Expiry(winrt::hstring const& value) { m_expiry = value; }
        void SetExpiry(winrt::hstring const& value) { SetProperty(m_expiry, value, L"Expiry"); }
        winrt::hstring Cvv() const { return m_cvv; }
        void Cvv(winrt::hstring const& value) { m_cvv = value; }
        void SetCvv(winrt::hstring const& value) { SetProperty(m_cvv, value, L"Cvv"); }
        winrt::hstring ErrorMessage() const { return m_errorMessage; }
        void SetErrorMessage(winrt::hstring const& value) { SetProperty(m_errorMessage, value, L"ErrorMessage"); }
        bool CanConfirm() const { return m_canConfirm; }
        void SetCanConfirm(bool value) { SetProperty(m_canConfirm, value, L"CanConfirm"); }

        void Confirm();
        void BackToResults();

    private:
        winrt::hstring m_flightText;
        winrt::hstring m_priceText;
        winrt::hstring m_frequentHint;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_passengers = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_paymentMethodIndex = 0;
        winrt::hstring m_cardHolder;
        winrt::hstring m_cardNumber;
        winrt::hstring m_expiry;
        winrt::hstring m_cvv;
        winrt::hstring m_errorMessage;
        bool m_canConfirm = false;

        std::vector<Customer> m_frequent;
        int m_passengerCount = 0;
        void Fail(std::string const& message);
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct CheckoutViewModel : CheckoutViewModelT<CheckoutViewModel, implementation::CheckoutViewModel>
    {
    };
}

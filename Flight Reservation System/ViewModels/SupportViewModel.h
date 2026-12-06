#pragma once

#include "SupportViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct SupportViewModel : SupportViewModelT<SupportViewModel>, BindableBase<SupportViewModel>
    {
        SupportViewModel();

        winrt::hstring MessageText() const { return m_messageText; }
        void MessageText(winrt::hstring const& value) { m_messageText = value; }
        void SetMessageText(winrt::hstring const& value) { SetProperty(m_messageText, value, L"MessageText"); }
        winrt::hstring Status() const { return m_status; }
        void SetStatus(winrt::hstring const& value) { SetProperty(m_status, value, L"Status"); }
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> History() const { return m_history; }

        void Send();

    private:
        winrt::hstring m_messageText;
        winrt::hstring m_status;
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_history = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();

        void LoadHistory();
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct SupportViewModel : SupportViewModelT<SupportViewModel, implementation::SupportViewModel>
    {
    };
}

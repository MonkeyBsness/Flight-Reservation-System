#pragma once

#include "AgentMessagesViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct AgentMessagesViewModel : AgentMessagesViewModelT<AgentMessagesViewModel>, BindableBase<AgentMessagesViewModel>
    {
        AgentMessagesViewModel();

        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> Items() const { return m_items; }
        int32_t SelectedIndex() const { return m_selectedIndex; }
        void SelectedIndex(int32_t value);
        void SetSelectedIndex(int32_t value) { SetProperty(m_selectedIndex, value, L"SelectedIndex"); }
        winrt::Windows::Foundation::IReference<bool> ShowAnswered() const { return Ui::BoolRef(m_showAnswered); }
        void ShowAnswered(winrt::Windows::Foundation::IReference<bool> const& value);
        void SetShowAnswered(bool value) { SetProperty(m_showAnswered, value, L"ShowAnswered"); }
        winrt::hstring Detail() const { return m_detail; }
        void SetDetail(winrt::hstring const& value) { SetProperty(m_detail, value, L"Detail"); }
        winrt::hstring ReplyText() const { return m_replyText; }
        void ReplyText(winrt::hstring const& value) { m_replyText = value; }
        void SetReplyText(winrt::hstring const& value) { SetProperty(m_replyText, value, L"ReplyText"); }
        winrt::hstring Status() const { return m_status; }
        void SetStatus(winrt::hstring const& value) { SetProperty(m_status, value, L"Status"); }

        void Refresh();
        void SendReply();

    private:
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_items = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        int32_t m_selectedIndex = -1;
        bool m_showAnswered = false;
        winrt::hstring m_detail;
        winrt::hstring m_replyText;
        winrt::hstring m_status;

        std::vector<SupportMessageView> m_messages;
        void Load(int64_t keepMessageId);
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct AgentMessagesViewModel : AgentMessagesViewModelT<AgentMessagesViewModel, implementation::AgentMessagesViewModel>
    {
    };
}

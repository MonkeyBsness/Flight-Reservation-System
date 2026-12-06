#include "pch.h"
#include "AgentMessagesViewModel.h"
#if __has_include("AgentMessagesViewModel.g.cpp")
#include "AgentMessagesViewModel.g.cpp"
#endif

#include "../Services/Headers/SupportService.h"

namespace
{
    std::string OneLine(std::string text, size_t maxLength)
    {
        for (auto& c : text)
            if (c == '\n' || c == '\r') c = ' ';
        if (text.size() > maxLength) text = text.substr(0, maxLength) + "...";
        return text;
    }
}

namespace winrt::Flight_Reservation_System::implementation
{
    AgentMessagesViewModel::AgentMessagesViewModel()
    {
        Load(0);
    }

    void AgentMessagesViewModel::Load(int64_t keepMessageId)
    {
        std::vector<SupportMessageView> list;
        auto error = Ui::Try([&] { list = AppHost::Get<SupportService>()->GetMessages(!m_showAnswered); });
        m_messages = list;

        std::vector<std::string> rows;
        for (auto const& m : m_messages)
        {
            std::string row = Ui::Pad("[" + ::ToString(m.status) + "]", 11) + TimeUtil::FormatTimestamp(m.createdAt) +
                              "  " + Ui::Pad(m.username, 12);
            if (!m.bookingCode.empty()) row += "[" + m.bookingCode + "] ";
            rows.push_back(row + OneLine(m.body, 70));
        }

        SetSelectedIndex(-1);
        SetDetail(L"");
        Ui::Fill(m_items, rows);

        for (size_t i = 0; i < m_messages.size(); ++i)
        {
            if (keepMessageId != 0 && m_messages[i].id == keepMessageId)
            {
                SelectedIndex(static_cast<int32_t>(i));
                Raise(L"SelectedIndex");
            }
        }
        SetStatus(Ui::H(error.empty() ? std::to_string(m_messages.size()) + " message(s)." : error));
    }

    void AgentMessagesViewModel::SelectedIndex(int32_t value)
    {
        if (value == m_selectedIndex) return;
        m_selectedIndex = value;
        if (value < 0 || value >= static_cast<int32_t>(m_messages.size()))
        {
            SetDetail(L"");
            return;
        }
        auto const& m = m_messages[value];
        std::string detail = "From: " + m.username + "\nSent: " + TimeUtil::FormatTimestamp(m.createdAt) +
                             "\nStatus: " + ::ToString(m.status);
        if (!m.bookingCode.empty()) detail += "\nBooking: " + m.bookingCode + " (open the Bookings tab to change it)";
        detail += "\n\n" + m.body;
        if (!m.reply.empty())
            detail += "\n\nReply from " + m.repliedBy + " (" + TimeUtil::FormatTimestamp(m.repliedAt) + "):\n" + m.reply;
        SetDetail(Ui::H(detail));
        SetReplyText(L"");
    }

    void AgentMessagesViewModel::ShowAnswered(winrt::Windows::Foundation::IReference<bool> const& value)
    {
        bool show = Ui::FromBoolRef(value);
        if (show == m_showAnswered) return;
        m_showAnswered = show;
        Load(0);
    }

    void AgentMessagesViewModel::Refresh()
    {
        int64_t keep = (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int32_t>(m_messages.size()))
            ? m_messages[m_selectedIndex].id : 0;
        Load(keep);
    }

    void AgentMessagesViewModel::SendReply()
    {
        if (m_selectedIndex < 0 || m_selectedIndex >= static_cast<int32_t>(m_messages.size()))
        {
            SetStatus(L"Select a message first.");
            return;
        }
        int64_t id = m_messages[m_selectedIndex].id;
        auto error = Ui::Try([&] { AppHost::Get<SupportService>()->Reply(id, Ui::S(m_replyText)); });
        if (!error.empty())
        {
            SetStatus(Ui::H(error));
            return;
        }
        SetReplyText(L"");
        Load(m_showAnswered ? id : 0);
        SetStatus(L"Reply sent. The customer will see it on their Customer service page.");
    }
}

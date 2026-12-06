#include "pch.h"
#include "SupportViewModel.h"
#if __has_include("SupportViewModel.g.cpp")
#include "SupportViewModel.g.cpp"
#endif

#include "../Services/Headers/SupportService.h"

namespace winrt::Flight_Reservation_System::implementation
{
    SupportViewModel::SupportViewModel()
    {
        LoadHistory();
    }

    void SupportViewModel::LoadHistory()
    {
        std::vector<SupportMessageView> list;
        auto error = Ui::Try([&] { list = AppHost::Get<SupportService>()->GetMyMessages(); });

        std::vector<std::string> rows;
        for (auto const& m : list)
        {
            std::string row = TimeUtil::FormatTimestamp(m.createdAt) + "  ·  " + ::ToString(m.status);
            if (!m.bookingCode.empty()) row += "  ·  Booking " + m.bookingCode;
            row += "\nYou: " + m.body + "\n";
            if (m.reply.empty())
                row += "Waiting for an agent to reply.";
            else
                row += "Agent " + m.repliedBy + " (" + TimeUtil::FormatTimestamp(m.repliedAt) + "): " + m.reply;
            rows.push_back(row);
        }
        Ui::Fill(m_history, rows);
        if (!error.empty()) SetStatus(Ui::H(error));
        else if (rows.empty()) SetStatus(L"You have not sent any messages yet.");
    }

    void SupportViewModel::Send()
    {
        auto error = Ui::Try([&] { AppHost::Get<SupportService>()->SubmitMessage(Ui::S(m_messageText)); });
        if (!error.empty())
        {
            SetStatus(Ui::H(error));
            return;
        }
        SetMessageText(L"");
        LoadHistory();
        SetStatus(L"Your message has been sent. An agent will reply here.");
    }
}

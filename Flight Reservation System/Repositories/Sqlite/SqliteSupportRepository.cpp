#include "pch.h"
#include "SqliteRepositories.h"

namespace
{
    constexpr const char* kCols =
        "SELECT id, user_id, booking_id, body, status, reply, replied_by, created_at, replied_at "
        "FROM Support_Messages ";

    SupportMessage ReadMessage(Statement& st)
    {
        SupportMessage m;
        m.id = st.GetInt(0);
        m.userId = st.GetInt(1);
        m.bookingId = st.GetOptionalInt(2);
        m.body = st.GetText(3);
        m.status = static_cast<SupportStatus>(st.GetInt(4));
        m.reply = st.GetText(5);
        m.repliedBy = st.GetOptionalInt(6);
        m.createdAt = st.GetInt(7);
        m.repliedAt = st.GetOptionalInt(8);
        return m;
    }

    std::vector<SupportMessage> ReadAll(Statement& st)
    {
        std::vector<SupportMessage> out;
        while (st.Step()) out.push_back(ReadMessage(st));
        return out;
    }
}

int64_t SqliteSupportRepository::Add(const SupportMessage& m)
{
    auto st = m_db->Prepare(
        "INSERT INTO Support_Messages (user_id, booking_id, body, status, reply, created_at) "
        "VALUES (?1, ?2, ?3, ?4, '', ?5)");
    st.BindInt(1, m.userId);
    st.BindOptionalInt(2, m.bookingId);
    st.BindText(3, m.body);
    st.BindInt(4, static_cast<int>(m.status));
    st.BindInt(5, m.createdAt);
    st.Step();
    return m_db->LastInsertRowId();
}

std::optional<SupportMessage> SqliteSupportRepository::FindById(int64_t id)
{
    auto st = m_db->Prepare((std::string(kCols) + "WHERE id = ?1").c_str());
    st.BindInt(1, id);
    if (st.Step()) return ReadMessage(st);
    return std::nullopt;
}

std::vector<SupportMessage> SqliteSupportRepository::FindByUser(int64_t userId)
{
    auto st = m_db->Prepare((std::string(kCols) + "WHERE user_id = ?1 ORDER BY created_at DESC, id DESC").c_str());
    st.BindInt(1, userId);
    return ReadAll(st);
}

std::vector<SupportMessage> SqliteSupportRepository::FindAll(bool openOnly)
{
    auto st = m_db->Prepare((std::string(kCols) +
        (openOnly ? "WHERE status = 0 " : "") +
        "ORDER BY status ASC, created_at DESC, id DESC").c_str());
    return ReadAll(st);
}

bool SqliteSupportRepository::HasOpenForBooking(int64_t bookingId)
{
    auto st = m_db->Prepare("SELECT 1 FROM Support_Messages WHERE booking_id = ?1 AND status = 0 LIMIT 1");
    st.BindInt(1, bookingId);
    return st.Step();
}

void SqliteSupportRepository::SaveReply(int64_t id, const std::string& reply, int64_t repliedBy, int64_t repliedAt)
{
    auto st = m_db->Prepare(
        "UPDATE Support_Messages SET reply = ?2, replied_by = ?3, replied_at = ?4, status = 1 WHERE id = ?1");
    st.BindInt(1, id);
    st.BindText(2, reply);
    st.BindInt(3, repliedBy);
    st.BindInt(4, repliedAt);
    st.Step();
}

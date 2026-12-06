#include "pch.h"
#include "Headers/SupportService.h"
#include "Headers/Validation.h"

SupportService::SupportService(std::shared_ptr<DatabaseManager> db,
                               std::shared_ptr<ISupportRepository> messages,
                               std::shared_ptr<IUserRepository> users,
                               std::shared_ptr<IReservationRepository> reservations,
                               std::shared_ptr<BookingService> bookingService,
                               std::shared_ptr<UserSession> session,
                               std::shared_ptr<IClock> clock)
    : m_db(std::move(db)), m_messages(std::move(messages)), m_users(std::move(users)),
      m_reservations(std::move(reservations)), m_bookingService(std::move(bookingService)),
      m_session(std::move(session)), m_clock(std::move(clock))
{
}

SupportMessageView SupportService::ToView(const SupportMessage& m)
{
    SupportMessageView v;
    v.id = m.id;
    if (auto u = m_users->FindById(m.userId)) v.username = u->username;
    if (m.bookingId)
        if (auto b = m_reservations->FindBookingById(*m.bookingId)) v.bookingCode = b->confirmationCode;
    v.body = m.body;
    v.status = m.status;
    v.reply = m.reply;
    if (m.repliedBy)
        if (auto u = m_users->FindById(*m.repliedBy)) v.repliedBy = u->username;
    v.createdAt = m.createdAt;
    v.repliedAt = m.repliedAt.value_or(0);
    return v;
}

SupportMessageView SupportService::AddInternal(const UserInfo& me, const std::string& body,
                                               std::optional<int64_t> bookingId)
{
    SupportMessage m;
    m.userId = me.id;
    m.bookingId = bookingId;
    m.body = body;
    m.status = SupportStatus::Open;
    m.createdAt = m_clock->NowUnix();
    m.id = m_messages->Add(m);
    return ToView(m);
}

SupportMessageView SupportService::SubmitMessage(const std::string& text)
{
    auto me = m_session->RequireUser();
    std::string body = Validation::Trim(text);
    if (body.empty()) throw ValidationError("Please enter a message.");
    if (body.size() > kMaxLength) throw ValidationError("The message is too long (max 2000 characters).");

    DatabaseManager::Transaction tx(*m_db);
    auto view = AddInternal(me, body, std::nullopt);
    tx.Commit();
    return view;
}

SupportMessageView SupportService::RequestBookingChange(int64_t bookingId, const std::string& note)
{
    auto me = m_session->RequireUser();
    auto details = m_bookingService->GetBooking(bookingId);
    if (details.booking.status != BookingStatus::Confirmed && details.booking.status != BookingStatus::PendingPayment)
        throw ConflictError("Only active bookings can be changed.");

    std::string body = "Change request for booking " + details.booking.confirmationCode + ": " +
                       details.flight.flightNumber + " " + details.flight.from.code + " -> " +
                       details.flight.to.code + " on " + DateUtil::Format(details.flight.departureDate) +
                       ", " + std::to_string(details.reservations.size()) + " passenger(s).";
    std::string extra = Validation::Trim(note);
    if (!extra.empty()) body += " Note: " + extra;

    DatabaseManager::Transaction tx(*m_db);
    if (m_messages->HasOpenForBooking(bookingId))
        throw ConflictError("A change request for this booking is already waiting for an agent.");
    auto view = AddInternal(me, body, bookingId);
    tx.Commit();
    return view;
}

std::vector<SupportMessageView> SupportService::GetMyMessages()
{
    auto me = m_session->RequireUser();
    auto lock = m_db->Lock();
    std::vector<SupportMessageView> out;
    for (const auto& m : m_messages->FindByUser(me.id)) out.push_back(ToView(m));
    return out;
}

std::vector<SupportMessageView> SupportService::GetMessages(bool openOnly)
{
    m_session->RequireStaff();
    auto lock = m_db->Lock();
    std::vector<SupportMessageView> out;
    for (const auto& m : m_messages->FindAll(openOnly)) out.push_back(ToView(m));
    return out;
}

SupportMessageView SupportService::Reply(int64_t messageId, const std::string& reply)
{
    auto me = m_session->RequireStaff();
    std::string text = Validation::Trim(reply);
    if (text.empty()) throw ValidationError("Please enter a reply.");
    if (text.size() > kMaxLength) throw ValidationError("The reply is too long (max 2000 characters).");

    DatabaseManager::Transaction tx(*m_db);
    if (!m_messages->FindById(messageId)) throw NotFoundError("Message not found.");
    m_messages->SaveReply(messageId, text, me.id, m_clock->NowUnix());
    auto view = ToView(*m_messages->FindById(messageId));
    tx.Commit();
    return view;
}

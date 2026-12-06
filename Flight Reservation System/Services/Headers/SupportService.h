#pragma once

#include "../../Common/Clock.h"
#include "../../Data/DatabaseManager.h"
#include "../../Repositories/IReservationRepository.h"
#include "../../Repositories/ISupportRepository.h"
#include "../../Repositories/IUserRepository.h"
#include "BookingService.h"
#include "Dto.h"
#include "UserSession.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

// Handles customer support messages, booking-change requests, and agent replies.
class SupportService
{
public:
    static constexpr size_t kMaxLength = 2000;

    SupportService(std::shared_ptr<DatabaseManager> db,
                   std::shared_ptr<ISupportRepository> messages,
                   std::shared_ptr<IUserRepository> users,
                   std::shared_ptr<IReservationRepository> reservations,
                   std::shared_ptr<BookingService> bookingService,
                   std::shared_ptr<UserSession> session,
                   std::shared_ptr<IClock> clock);

    SupportMessageView              SubmitMessage(const std::string& text);
    // Submits a support ticket linked to a specific booking requesting a schedule change.
    SupportMessageView              RequestBookingChange(int64_t bookingId, const std::string& note = "");
    std::vector<SupportMessageView> GetMyMessages();

    std::vector<SupportMessageView> GetMessages(bool openOnly);
    SupportMessageView              Reply(int64_t messageId, const std::string& reply);

private:
    SupportMessageView ToView(const SupportMessage& m);
    SupportMessageView AddInternal(const UserInfo& me, const std::string& body, std::optional<int64_t> bookingId);

    std::shared_ptr<DatabaseManager>        m_db;
    std::shared_ptr<ISupportRepository>     m_messages;
    std::shared_ptr<IUserRepository>        m_users;
    std::shared_ptr<IReservationRepository> m_reservations;
    std::shared_ptr<BookingService>         m_bookingService;
    std::shared_ptr<UserSession>            m_session;
    std::shared_ptr<IClock>                 m_clock;
};

#pragma once

#include "../../Common/Clock.h"
#include "../../Data/DatabaseManager.h"
#include "../../Repositories/IPaymentRepository.h"
#include "../../Repositories/IReservationRepository.h"
#include "BookingService.h"
#include "Dto.h"
#include "UserSession.h"

#include <memory>
#include <string>
#include <vector>

// Validates card input and processes simulated payments to confirm pending bookings.
class PaymentService
{
public:
    static constexpr const char* kDeclinedTestCard = "4000000000000002";

    PaymentService(std::shared_ptr<DatabaseManager> db,
                   std::shared_ptr<BookingService> bookingService,
                   std::shared_ptr<IReservationRepository> reservations,
                   std::shared_ptr<IPaymentRepository> payments,
                   std::shared_ptr<UserSession> session,
                   std::shared_ptr<IClock> clock);

    // Charges the remaining balance for a booking and marks it Confirmed on success.
    BookingDetails PayBooking(int64_t bookingId, const PaymentRequest& request);

    std::vector<Payment> GetPayments(int64_t bookingId);

    static std::string DigitsOnly(const std::string& s);
    // Validates a card number checksum using the Luhn algorithm.
    static bool        IsLuhnValid(const std::string& cardNumber);
    static std::string CardBrand(const std::string& cardNumber);

    void ValidateRequest(const PaymentRequest& request) const;

private:

    std::shared_ptr<DatabaseManager>        m_db;
    std::shared_ptr<BookingService>         m_bookingService;
    std::shared_ptr<IReservationRepository> m_reservations;
    std::shared_ptr<IPaymentRepository>     m_payments;
    std::shared_ptr<UserSession>            m_session;
    std::shared_ptr<IClock>                 m_clock;
};

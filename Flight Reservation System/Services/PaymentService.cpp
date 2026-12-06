#include "pch.h"
#include "Headers/PaymentService.h"
#include "Headers/Validation.h"

#include <cctype>

PaymentService::PaymentService(std::shared_ptr<DatabaseManager> db,
                               std::shared_ptr<BookingService> bookingService,
                               std::shared_ptr<IReservationRepository> reservations,
                               std::shared_ptr<IPaymentRepository> payments,
                               std::shared_ptr<UserSession> session,
                               std::shared_ptr<IClock> clock)
    : m_db(std::move(db)), m_bookingService(std::move(bookingService)), m_reservations(std::move(reservations)),
      m_payments(std::move(payments)), m_session(std::move(session)), m_clock(std::move(clock))
{
}

std::string PaymentService::DigitsOnly(const std::string& s)
{
    std::string d;
    for (char c : s)
        if (std::isdigit(static_cast<unsigned char>(c))) d += c;
    return d;
}

bool PaymentService::IsLuhnValid(const std::string& cardNumber)
{
    std::string digits = DigitsOnly(cardNumber);
    if (digits.size() < 12 || digits.size() > 19) return false;
    int sum = 0;
    bool doubleIt = false;
    for (auto it = digits.rbegin(); it != digits.rend(); ++it)
    {
        int d = *it - '0';
        if (doubleIt) { d *= 2; if (d > 9) d -= 9; }
        sum += d;
        doubleIt = !doubleIt;
    }
    return sum % 10 == 0;
}

std::string PaymentService::CardBrand(const std::string& cardNumber)
{
    std::string d = DigitsOnly(cardNumber);
    if (d.empty()) return "Card";
    if (d[0] == '4') return "Visa";
    if (d.size() >= 2 && d[0] == '5' && d[1] >= '1' && d[1] <= '5') return "Mastercard";
    if (d.size() >= 2 && d[0] == '3' && (d[1] == '4' || d[1] == '7')) return "Amex";
    return "Card";
}

void PaymentService::ValidateRequest(const PaymentRequest& r) const
{
    if (Validation::Trim(r.cardHolder).empty())
        throw ValidationError("Please enter the card holder's name.");
    if (!IsLuhnValid(r.cardNumber))
        throw ValidationError("The card number is not valid.");
    if (r.expiryMonth < 1 || r.expiryMonth > 12 || r.expiryYear < 2000 || r.expiryYear > 2100)
        throw ValidationError("Please enter a valid expiry date.");
    int32_t today = m_clock->TodayLocal();
    if (r.expiryYear * 100 + r.expiryMonth < DateUtil::Year(today) * 100 + DateUtil::Month(today))
        throw ValidationError("This card has expired.");
    std::string cvv = Validation::Trim(r.cvv);
    if ((cvv.size() != 3 && cvv.size() != 4) || DigitsOnly(cvv) != cvv)
        throw ValidationError("The security code (CVV) must be 3 or 4 digits.");
}

BookingDetails PaymentService::PayBooking(int64_t bookingId, const PaymentRequest& request)
{
    m_session->RequireUser();
    ValidateRequest(request);
    std::string digits = DigitsOnly(request.cardNumber);
    bool declined = false;

    {
        DatabaseManager::Transaction tx(*m_db);
        int64_t now = m_clock->NowUnix();
        m_reservations->ExpireStaleHolds(now);

        auto booking = m_bookingService->RequireAccessibleBooking(bookingId, true);
        if (booking.status == BookingStatus::Expired)
            throw ConflictError("The seat hold for this booking has expired. Please book again.");
        if (booking.status != BookingStatus::PendingPayment)
            throw ConflictError("This booking does not need payment.");

        auto details = m_bookingService->LoadDetails(booking);
        if (!details.canPay)
            throw ConflictError("This booking can no longer be paid for.");
        if (details.balanceDueCents <= 0)
            throw ConflictError("Nothing to pay for this booking.");

        Payment p;
        p.bookingId = bookingId;
        p.type = PaymentType::Charge;
        p.method = request.method;
        p.amountCents = details.balanceDueCents;
        p.cardHolder = Validation::Trim(request.cardHolder);
        p.cardLast4 = digits.substr(digits.size() - 4);
        p.createdAt = now;

        declined = digits == kDeclinedTestCard;
        p.status = declined ? PaymentStatus::Declined : PaymentStatus::Succeeded;
        m_payments->Add(p);

        if (!declined)
        {
            for (auto r : m_reservations->FindReservationsByBooking(bookingId))
            {
                if (r.status != ReservationStatus::Held) continue;
                r.status = ReservationStatus::Confirmed;
                m_reservations->UpdateReservation(r);
            }
            m_reservations->UpdateBookingStatus(bookingId, BookingStatus::Confirmed);
        }
        tx.Commit();
    }

    if (declined)
        throw PaymentDeclinedError("The payment was declined by the card issuer (simulated). Please use another card.");

    auto lock = m_db->Lock();
    return m_bookingService->LoadDetails(*m_reservations->FindBookingById(bookingId));
}

std::vector<Payment> PaymentService::GetPayments(int64_t bookingId)
{
    auto lock = m_db->Lock();
    m_bookingService->RequireAccessibleBooking(bookingId, false);
    return m_payments->FindByBooking(bookingId);
}

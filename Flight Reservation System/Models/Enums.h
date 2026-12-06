#pragma once

#include <string>

enum class UserRole : int
{
    Customer = 0,
    Agent    = 1,
    Admin    = 2
};

enum class SeatClass : int
{
    Economy        = 0,
    PremiumEconomy = 1,
    Business       = 2,
    First          = 3
};
inline constexpr int kSeatClassCount = 4;

enum class FlightInstanceStatus : int
{
    Scheduled = 0,
    Cancelled = 1
};

enum class BookingStatus : int
{
    PendingPayment = 0,
    Confirmed      = 1,
    Cancelled      = 2,
    Expired        = 3
};

enum class ReservationStatus : int
{
    Held      = 0,
    Confirmed = 1,
    Cancelled = 2,
    Expired   = 3
};

enum class PaymentType : int
{
    Charge = 0,
    Refund = 1
};

enum class PaymentMethod : int
{
    CreditCard = 0,
    DebitCard  = 1
};

enum class PaymentStatus : int
{
    Succeeded = 0,
    Declined  = 1
};

enum class SupportStatus : int
{
    Open     = 0,
    Answered = 1
};

inline std::string ToString(UserRole r)
{
    switch (r)
    {
    case UserRole::Customer: return "Customer";
    case UserRole::Agent:    return "Flight Agent";
    case UserRole::Admin:    return "Administrator";
    }
    return "Unknown";
}

inline std::string ToString(SeatClass c)
{
    switch (c)
    {
    case SeatClass::Economy:        return "Economy";
    case SeatClass::PremiumEconomy: return "Premium Economy";
    case SeatClass::Business:       return "Business";
    case SeatClass::First:          return "First";
    }
    return "Unknown";
}

inline std::string ToString(FlightInstanceStatus s)
{
    return s == FlightInstanceStatus::Cancelled ? "Cancelled" : "Scheduled";
}

inline std::string ToString(BookingStatus s)
{
    switch (s)
    {
    case BookingStatus::PendingPayment: return "Pending Payment";
    case BookingStatus::Confirmed:      return "Confirmed";
    case BookingStatus::Cancelled:      return "Cancelled";
    case BookingStatus::Expired:        return "Expired";
    }
    return "Unknown";
}

inline std::string ToString(ReservationStatus s)
{
    switch (s)
    {
    case ReservationStatus::Held:      return "Held";
    case ReservationStatus::Confirmed: return "Confirmed";
    case ReservationStatus::Cancelled: return "Cancelled";
    case ReservationStatus::Expired:   return "Expired";
    }
    return "Unknown";
}

inline std::string ToString(PaymentType t)   { return t == PaymentType::Refund ? "Refund" : "Charge"; }
inline std::string ToString(PaymentMethod m) { return m == PaymentMethod::DebitCard ? "Debit Card" : "Credit Card"; }
inline std::string ToString(PaymentStatus s) { return s == PaymentStatus::Declined ? "Declined" : "Succeeded"; }

inline std::string ToString(SupportStatus s) { return s == SupportStatus::Answered ? "Answered" : "Open"; }

// Returns true if the reservation still occupies a seat (Held or Confirmed).
inline bool IsActive(ReservationStatus s)
{
    return s == ReservationStatus::Held || s == ReservationStatus::Confirmed;
}

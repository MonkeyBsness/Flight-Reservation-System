#pragma once

#include "Enums.h"

#include <cstdint>
#include <string>

// Order grouping one or more passenger seat reservations under a single confirmation code.
class Booking
{
public:
    int64_t       id = 0;
    std::string   confirmationCode;
    int64_t       userId = 0;
    BookingStatus status = BookingStatus::PendingPayment;
    int64_t       createdAt = 0;
    int64_t       holdExpiresAt = 0;
};

// Individual passenger seat assignment on a specific flight instance.
class Reservation
{
public:
    int64_t           id = 0;
    int64_t           bookingId = 0;
    int64_t           customerId = 0;
    int64_t           reservedFlightId = 0;
    SeatClass         seatClass = SeatClass::Economy;
    int               seatIndex = 0;
    int64_t           priceCents = 0;
    ReservationStatus status = ReservationStatus::Held;
};

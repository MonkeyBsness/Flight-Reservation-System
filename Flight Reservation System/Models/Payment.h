#pragma once

#include "Enums.h"

#include <cstdint>
#include <string>

// Simulated charge or refund record associated with a booking.
class Payment
{
public:
    int64_t       id = 0;
    int64_t       bookingId = 0;
    PaymentType   type = PaymentType::Charge;
    PaymentMethod method = PaymentMethod::CreditCard;
    int64_t       amountCents = 0;
    std::string   cardHolder;
    std::string   cardLast4;
    PaymentStatus status = PaymentStatus::Succeeded;
    int64_t       createdAt = 0;
};

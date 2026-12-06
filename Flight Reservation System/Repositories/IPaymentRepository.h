#pragma once

#include "../Models/Payment.h"

#include <cstdint>
#include <vector>

// Persistence interface for booking payment and refund records.
class IPaymentRepository
{
public:
    virtual ~IPaymentRepository() = default;

    virtual int64_t              Add(const Payment& payment) = 0;
    virtual std::vector<Payment> FindByBooking(int64_t bookingId) = 0;
};

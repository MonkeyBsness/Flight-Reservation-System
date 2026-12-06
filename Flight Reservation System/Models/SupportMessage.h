#pragma once

#include "Enums.h"

#include <cstdint>
#include <optional>
#include <string>

// Customer support inquiry or booking-change request with optional agent reply.
class SupportMessage
{
public:
    int64_t                id = 0;
    int64_t                userId = 0;
    std::optional<int64_t> bookingId;
    std::string            body;
    SupportStatus          status = SupportStatus::Open;
    std::string            reply;
    std::optional<int64_t> repliedBy;
    int64_t                createdAt = 0;
    std::optional<int64_t> repliedAt;
};

#pragma once

#include "../Models/SupportMessage.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// Persistence interface for customer support messages and agent replies.
class ISupportRepository
{
public:
    virtual ~ISupportRepository() = default;

    virtual int64_t                       Add(const SupportMessage& message) = 0;
    virtual std::optional<SupportMessage> FindById(int64_t id) = 0;
    virtual std::vector<SupportMessage>   FindByUser(int64_t userId) = 0;
    virtual std::vector<SupportMessage>   FindAll(bool openOnly) = 0;
    virtual bool                          HasOpenForBooking(int64_t bookingId) = 0;
    virtual void                          SaveReply(int64_t id, const std::string& reply, int64_t repliedBy,
                                                    int64_t repliedAt) = 0;
};

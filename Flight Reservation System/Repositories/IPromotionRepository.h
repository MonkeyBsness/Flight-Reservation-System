#pragma once

#include "../Models/Promotion.h"

#include <cstdint>
#include <optional>
#include <vector>

struct PromotionLogEntry
{
    int     yearMonth = 0;
    int64_t promotionId = 0;
    bool    shown = false;
};

// Persistence interface for promotions and monthly display tracking.
class IPromotionRepository
{
public:
    virtual ~IPromotionRepository() = default;

    virtual std::vector<Promotion>   GetAll(bool activeOnly) = 0;
    virtual std::optional<Promotion> FindById(int64_t id) = 0;
    virtual int64_t                  Add(const Promotion& p) = 0;
    virtual bool                     Update(const Promotion& p) = 0;
    virtual bool                     Remove(int64_t id) = 0;

    virtual std::optional<PromotionLogEntry> FindLog(int yearMonth) = 0;
    virtual void                             SaveLog(const PromotionLogEntry& entry) = 0;
};

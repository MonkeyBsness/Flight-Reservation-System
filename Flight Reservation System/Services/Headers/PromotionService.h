#pragma once

#include "../../Common/Clock.h"
#include "../../Data/DatabaseManager.h"
#include "../../Repositories/IPromotionRepository.h"
#include "UserSession.h"

#include <memory>
#include <optional>
#include <random>
#include <vector>

// Manages promotional offers and selects one monthly promotion to display.
class PromotionService
{
public:
    PromotionService(std::shared_ptr<DatabaseManager> db,
                     std::shared_ptr<IPromotionRepository> promotions,
                     std::shared_ptr<UserSession> session,
                     std::shared_ptr<IClock> clock,
                     unsigned seed = std::random_device{}());

    // Returns this month's promotion if not yet shown, marking it as shown.
    std::optional<Promotion> GetPromotionToShow();

    std::optional<Promotion> GetCurrentPromotion();

    std::vector<Promotion> GetAllPromotions();
    Promotion              AddPromotion(const Promotion& p);
    Promotion              UpdatePromotion(const Promotion& p);
    void                   RemovePromotion(int64_t id);

private:
    std::optional<PromotionLogEntry> EnsureMonthSelection();
    Promotion Normalize(const Promotion& p) const;

    std::shared_ptr<DatabaseManager>      m_db;
    std::shared_ptr<IPromotionRepository> m_promotions;
    std::shared_ptr<UserSession>          m_session;
    std::shared_ptr<IClock>               m_clock;
    std::mt19937                          m_rng;
};

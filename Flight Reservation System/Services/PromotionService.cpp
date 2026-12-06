#include "pch.h"
#include "Headers/PromotionService.h"
#include "Headers/Validation.h"

PromotionService::PromotionService(std::shared_ptr<DatabaseManager> db,
                                   std::shared_ptr<IPromotionRepository> promotions,
                                   std::shared_ptr<UserSession> session,
                                   std::shared_ptr<IClock> clock,
                                   unsigned seed)
    : m_db(std::move(db)), m_promotions(std::move(promotions)), m_session(std::move(session)),
      m_clock(std::move(clock)), m_rng(seed)
{
}

std::optional<PromotionLogEntry> PromotionService::EnsureMonthSelection()
{
    int32_t today = m_clock->TodayLocal();
    int yearMonth = DateUtil::Year(today) * 100 + DateUtil::Month(today);

    auto log = m_promotions->FindLog(yearMonth);
    if (log && m_promotions->FindById(log->promotionId)) return log;

    auto candidates = m_promotions->GetAll(true);
    if (candidates.empty()) return std::nullopt;

    std::uniform_int_distribution<size_t> dist(0, candidates.size() - 1);
    PromotionLogEntry entry;
    entry.yearMonth = yearMonth;
    entry.promotionId = candidates[dist(m_rng)].id;
    entry.shown = false;
    m_promotions->SaveLog(entry);
    return entry;
}

std::optional<Promotion> PromotionService::GetPromotionToShow()
{
    DatabaseManager::Transaction tx(*m_db);
    auto entry = EnsureMonthSelection();
    if (!entry || entry->shown)
    {
        tx.Commit();
        return std::nullopt;
    }
    entry->shown = true;
    m_promotions->SaveLog(*entry);
    auto promo = m_promotions->FindById(entry->promotionId);
    tx.Commit();
    return promo;
}

std::optional<Promotion> PromotionService::GetCurrentPromotion()
{
    DatabaseManager::Transaction tx(*m_db);
    auto entry = EnsureMonthSelection();
    std::optional<Promotion> promo;
    if (entry) promo = m_promotions->FindById(entry->promotionId);
    tx.Commit();
    return promo;
}

Promotion PromotionService::Normalize(const Promotion& input) const
{
    Promotion p = input;
    p.title = Validation::Trim(p.title);
    p.description = Validation::Trim(p.description);
    if (p.title.empty()) throw ValidationError("Promotion title is required.");
    if (p.discountPercent < 0 || p.discountPercent > 100)
        throw ValidationError("Discount must be between 0 and 100 percent.");
    return p;
}

std::vector<Promotion> PromotionService::GetAllPromotions()
{
    m_session->RequireAdmin();
    auto lock = m_db->Lock();
    return m_promotions->GetAll(false);
}

Promotion PromotionService::AddPromotion(const Promotion& input)
{
    m_session->RequireAdmin();
    auto p = Normalize(input);
    DatabaseManager::Transaction tx(*m_db);
    p.id = m_promotions->Add(p);
    tx.Commit();
    return p;
}

Promotion PromotionService::UpdatePromotion(const Promotion& input)
{
    m_session->RequireAdmin();
    auto p = Normalize(input);
    DatabaseManager::Transaction tx(*m_db);
    if (!m_promotions->Update(p)) throw NotFoundError("Promotion not found.");
    tx.Commit();
    return p;
}

void PromotionService::RemovePromotion(int64_t id)
{
    m_session->RequireAdmin();
    DatabaseManager::Transaction tx(*m_db);
    if (!m_promotions->Remove(id)) throw NotFoundError("Promotion not found.");
    tx.Commit();
}

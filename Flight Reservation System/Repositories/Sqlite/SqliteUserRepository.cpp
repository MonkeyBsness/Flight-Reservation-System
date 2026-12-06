#include "pch.h"
#include "SqliteRepositories.h"

namespace
{
    constexpr const char* kUserCols =
        "SELECT id, username, password_hash, salt, role, self_customer, is_active, created_at FROM Users ";

    User ReadUser(Statement& st)
    {
        User u;
        u.id = st.GetInt(0);
        u.username = st.GetText(1);
        u.passwordHash = st.GetText(2);
        u.salt = st.GetText(3);
        u.role = static_cast<UserRole>(st.GetInt(4));
        u.selfCustomerId = st.GetInt(5);
        u.isActive = st.GetInt(6) != 0;
        u.createdAt = st.GetInt(7);
        return u;
    }
}

int64_t SqliteUserRepository::Add(const User& u)
{
    auto st = m_db->Prepare(
        "INSERT INTO Users (username, password_hash, salt, role, self_customer, is_active, created_at) "
        "VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7)");
    st.BindText(1, u.username);
    st.BindText(2, u.passwordHash);
    st.BindText(3, u.salt);
    st.BindInt(4, static_cast<int>(u.role));
    st.BindInt(5, u.selfCustomerId);
    st.BindInt(6, u.isActive ? 1 : 0);
    st.BindInt(7, u.createdAt);
    st.Step();
    return m_db->LastInsertRowId();
}

std::optional<User> SqliteUserRepository::FindById(int64_t id)
{
    auto st = m_db->Prepare((std::string(kUserCols) + "WHERE id = ?1").c_str());
    st.BindInt(1, id);
    if (st.Step()) return ReadUser(st);
    return std::nullopt;
}

std::optional<User> SqliteUserRepository::FindByUsername(const std::string& username)
{
    auto st = m_db->Prepare((std::string(kUserCols) + "WHERE username = ?1").c_str());
    st.BindText(1, username);
    if (st.Step()) return ReadUser(st);
    return std::nullopt;
}

bool SqliteUserRepository::UsernameExists(const std::string& username)
{
    auto st = m_db->Prepare("SELECT 1 FROM Users WHERE username = ?1");
    st.BindText(1, username);
    return st.Step();
}

std::vector<User> SqliteUserRepository::GetAll()
{
    auto st = m_db->Prepare((std::string(kUserCols) + "ORDER BY role DESC, username").c_str());
    std::vector<User> out;
    while (st.Step()) out.push_back(ReadUser(st));
    return out;
}

int SqliteUserRepository::CountActiveByRole(UserRole role)
{
    auto st = m_db->Prepare("SELECT COUNT(*) FROM Users WHERE role = ?1 AND is_active = 1");
    st.BindInt(1, static_cast<int>(role));
    st.Step();
    return static_cast<int>(st.GetInt(0));
}

void SqliteUserRepository::UpdatePassword(int64_t id, const std::string& hash, const std::string& salt)
{
    auto st = m_db->Prepare("UPDATE Users SET password_hash = ?2, salt = ?3 WHERE id = ?1");
    st.BindInt(1, id);
    st.BindText(2, hash);
    st.BindText(3, salt);
    st.Step();
}

void SqliteUserRepository::UpdateRole(int64_t id, UserRole role)
{
    auto st = m_db->Prepare("UPDATE Users SET role = ?2 WHERE id = ?1");
    st.BindInt(1, id);
    st.BindInt(2, static_cast<int>(role));
    st.Step();
}

void SqliteUserRepository::SetActive(int64_t id, bool active)
{
    auto st = m_db->Prepare("UPDATE Users SET is_active = ?2 WHERE id = ?1");
    st.BindInt(1, id);
    st.BindInt(2, active ? 1 : 0);
    st.Step();
}

int64_t SqlitePaymentRepository::Add(const Payment& p)
{
    auto st = m_db->Prepare(
        "INSERT INTO Payments (booking_id, type, method, amount_cents, card_holder, card_last4, status, created_at) "
        "VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8)");
    st.BindInt(1, p.bookingId);
    st.BindInt(2, static_cast<int>(p.type));
    st.BindInt(3, static_cast<int>(p.method));
    st.BindInt(4, p.amountCents);
    st.BindText(5, p.cardHolder);
    st.BindText(6, p.cardLast4);
    st.BindInt(7, static_cast<int>(p.status));
    st.BindInt(8, p.createdAt);
    st.Step();
    return m_db->LastInsertRowId();
}

std::vector<Payment> SqlitePaymentRepository::FindByBooking(int64_t bookingId)
{
    auto st = m_db->Prepare(
        "SELECT id, booking_id, type, method, amount_cents, card_holder, card_last4, status, created_at "
        "FROM Payments WHERE booking_id = ?1 ORDER BY created_at, id");
    st.BindInt(1, bookingId);
    std::vector<Payment> out;
    while (st.Step())
    {
        Payment p;
        p.id = st.GetInt(0);
        p.bookingId = st.GetInt(1);
        p.type = static_cast<PaymentType>(st.GetInt(2));
        p.method = static_cast<PaymentMethod>(st.GetInt(3));
        p.amountCents = st.GetInt(4);
        p.cardHolder = st.GetText(5);
        p.cardLast4 = st.GetText(6);
        p.status = static_cast<PaymentStatus>(st.GetInt(7));
        p.createdAt = st.GetInt(8);
        out.push_back(std::move(p));
    }
    return out;
}

namespace
{
    Promotion ReadPromotion(Statement& st)
    {
        Promotion p;
        p.id = st.GetInt(0);
        p.title = st.GetText(1);
        p.description = st.GetText(2);
        p.discountPercent = static_cast<int>(st.GetInt(3));
        p.isActive = st.GetInt(4) != 0;
        return p;
    }
}

std::vector<Promotion> SqlitePromotionRepository::GetAll(bool activeOnly)
{
    auto st = m_db->Prepare(activeOnly
        ? "SELECT id, title, description, discount_percent, is_active FROM Promotions WHERE is_active = 1 ORDER BY id"
        : "SELECT id, title, description, discount_percent, is_active FROM Promotions ORDER BY id");
    std::vector<Promotion> out;
    while (st.Step()) out.push_back(ReadPromotion(st));
    return out;
}

std::optional<Promotion> SqlitePromotionRepository::FindById(int64_t id)
{
    auto st = m_db->Prepare("SELECT id, title, description, discount_percent, is_active FROM Promotions WHERE id = ?1");
    st.BindInt(1, id);
    if (st.Step()) return ReadPromotion(st);
    return std::nullopt;
}

int64_t SqlitePromotionRepository::Add(const Promotion& p)
{
    auto st = m_db->Prepare(
        "INSERT INTO Promotions (title, description, discount_percent, is_active) VALUES (?1, ?2, ?3, ?4)");
    st.BindText(1, p.title);
    st.BindText(2, p.description);
    st.BindInt(3, p.discountPercent);
    st.BindInt(4, p.isActive ? 1 : 0);
    st.Step();
    return m_db->LastInsertRowId();
}

bool SqlitePromotionRepository::Update(const Promotion& p)
{
    auto st = m_db->Prepare(
        "UPDATE Promotions SET title = ?2, description = ?3, discount_percent = ?4, is_active = ?5 WHERE id = ?1");
    st.BindInt(1, p.id);
    st.BindText(2, p.title);
    st.BindText(3, p.description);
    st.BindInt(4, p.discountPercent);
    st.BindInt(5, p.isActive ? 1 : 0);
    st.Step();
    return m_db->Changes() > 0;
}

bool SqlitePromotionRepository::Remove(int64_t id)
{
    auto st = m_db->Prepare("DELETE FROM Promotions WHERE id = ?1");
    st.BindInt(1, id);
    st.Step();
    return m_db->Changes() > 0;
}

std::optional<PromotionLogEntry> SqlitePromotionRepository::FindLog(int yearMonth)
{
    auto st = m_db->Prepare("SELECT year_month, promotion_id, shown FROM Promotion_Log WHERE year_month = ?1");
    st.BindInt(1, yearMonth);
    if (!st.Step()) return std::nullopt;
    PromotionLogEntry e;
    e.yearMonth = static_cast<int>(st.GetInt(0));
    e.promotionId = st.GetInt(1);
    e.shown = st.GetInt(2) != 0;
    return e;
}

void SqlitePromotionRepository::SaveLog(const PromotionLogEntry& e)
{
    auto st = m_db->Prepare(
        "INSERT INTO Promotion_Log (year_month, promotion_id, shown) VALUES (?1, ?2, ?3) "
        "ON CONFLICT(year_month) DO UPDATE SET promotion_id = excluded.promotion_id, shown = excluded.shown");
    st.BindInt(1, e.yearMonth);
    st.BindInt(2, e.promotionId);
    st.BindInt(3, e.shown ? 1 : 0);
    st.Step();
}

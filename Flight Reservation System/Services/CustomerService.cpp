#include "pch.h"
#include "Headers/CustomerService.h"
#include "Headers/Validation.h"

CustomerService::CustomerService(std::shared_ptr<DatabaseManager> db,
                                 std::shared_ptr<ICustomerRepository> customers,
                                 std::shared_ptr<IUserRepository> users,
                                 std::shared_ptr<UserSession> session,
                                 std::shared_ptr<IClock> clock)
    : m_db(std::move(db)), m_customers(std::move(customers)), m_users(std::move(users)),
      m_session(std::move(session)), m_clock(std::move(clock))
{
}

bool CustomerService::CanActFor(int64_t customerId)
{
    auto me = m_session->CurrentUser();
    if (!me) return false;
    if (me->role != UserRole::Customer) return true;
    if (customerId == me->selfCustomerId) return true;
    auto lock = m_db->Lock();
    if (m_customers->IsSavedByUser(me->id, customerId)) return true;
    auto c = m_customers->FindById(customerId);
    return c && c->createdByUserId && *c->createdByUserId == me->id;
}

Customer CustomerService::GetMyProfile()
{
    auto me = m_session->RequireUser();
    auto lock = m_db->Lock();
    auto c = m_customers->FindById(me.selfCustomerId);
    if (!c) throw NotFoundError("Profile not found.");
    return *c;
}

Customer CustomerService::UpdateMyProfile(const Customer& profile)
{
    auto me = m_session->RequireUser();
    Customer c = Validation::NormalizeCustomer(profile, *m_clock);
    c.id = me.selfCustomerId;

    DatabaseManager::Transaction tx(*m_db);
    auto existing = m_customers->FindById(c.id);
    if (!existing) throw NotFoundError("Profile not found.");
    c.createdAt = existing->createdAt;
    c.createdByUserId = existing->createdByUserId;
    m_customers->Update(c);
    tx.Commit();
    return c;
}

std::vector<Customer> CustomerService::GetSavedPassengers()
{
    auto me = m_session->RequireUser();
    auto lock = m_db->Lock();
    return m_customers->FindSavedByUser(me.id);
}

std::vector<Customer> CustomerService::GetBookablePassengers()
{
    auto me = m_session->RequireUser();
    auto lock = m_db->Lock();
    std::vector<Customer> out;
    if (auto self = m_customers->FindById(me.selfCustomerId)) out.push_back(*self);
    for (auto& c : m_customers->FindSavedByUser(me.id))
        if (c.id != me.selfCustomerId) out.push_back(std::move(c));
    return out;
}

bool CustomerService::CanSaveMorePassengers()
{
    auto me = m_session->RequireUser();
    auto lock = m_db->Lock();
    return static_cast<int>(m_customers->FindSavedByUser(me.id).size()) + 1 < kMaxFrequentPassengers;
}

Customer CustomerService::AddPassenger(const Customer& passenger, bool saveAsFrequent)
{
    auto me = m_session->RequireUser();
    Customer c = Validation::NormalizeCustomer(passenger, *m_clock);
    c.createdAt = m_clock->NowUnix();
    c.createdByUserId = me.id;

    DatabaseManager::Transaction tx(*m_db);
    if (saveAsFrequent &&
        static_cast<int>(m_customers->FindSavedByUser(me.id).size()) + 1 >= kMaxFrequentPassengers)
        throw ConflictError("You can save up to " + std::to_string(kMaxFrequentPassengers) +
                            " frequent passengers, including yourself.");
    c.id = m_customers->Add(c);
    if (saveAsFrequent) m_customers->SaveForUser(me.id, c.id);
    tx.Commit();
    return c;
}

Customer CustomerService::AddSavedPassenger(const Customer& passenger)
{
    return AddPassenger(passenger, true);
}

Customer CustomerService::UpdateSavedPassenger(const Customer& passenger)
{
    auto me = m_session->RequireUser();
    Customer c = Validation::NormalizeCustomer(passenger, *m_clock);

    DatabaseManager::Transaction tx(*m_db);
    if (me.role == UserRole::Customer && !m_customers->IsSavedByUser(me.id, c.id))
        throw ForbiddenError("This passenger is not in your saved list.");
    auto existing = m_customers->FindById(c.id);
    if (!existing) throw NotFoundError("Passenger not found.");
    c.createdAt = existing->createdAt;
    c.createdByUserId = existing->createdByUserId;
    m_customers->Update(c);
    tx.Commit();
    return c;
}

void CustomerService::RemoveSavedPassenger(int64_t customerId)
{
    auto me = m_session->RequireUser();
    DatabaseManager::Transaction tx(*m_db);
    if (!m_customers->UnsaveForUser(me.id, customerId))
        throw NotFoundError("This passenger is not in your saved list.");
    if (!m_customers->HasReservations(customerId) && !m_customers->IsSelfOfAnyUser(customerId))
        m_customers->Remove(customerId);
    tx.Commit();
}

std::vector<Customer> CustomerService::SearchCustomers(const std::string& keyword, int limit)
{
    m_session->RequireStaff();
    auto lock = m_db->Lock();
    return m_customers->Search(Validation::Trim(keyword), limit);
}

Customer CustomerService::GetCustomer(int64_t customerId)
{
    m_session->RequireUser();
    if (!CanActFor(customerId)) throw ForbiddenError("You cannot view this passenger.");
    auto lock = m_db->Lock();
    auto c = m_customers->FindById(customerId);
    if (!c) throw NotFoundError("Passenger not found.");
    return *c;
}

Customer CustomerService::CreateCustomer(const Customer& customer)
{
    auto me = m_session->RequireStaff();
    Customer c = Validation::NormalizeCustomer(customer, *m_clock);
    c.createdAt = m_clock->NowUnix();
    c.createdByUserId = me.id;
    DatabaseManager::Transaction tx(*m_db);
    c.id = m_customers->Add(c);
    tx.Commit();
    return c;
}

Customer CustomerService::UpdateCustomer(const Customer& customer)
{
    m_session->RequireStaff();
    Customer c = Validation::NormalizeCustomer(customer, *m_clock);
    DatabaseManager::Transaction tx(*m_db);
    auto existing = m_customers->FindById(c.id);
    if (!existing) throw NotFoundError("Passenger not found.");
    c.createdAt = existing->createdAt;
    c.createdByUserId = existing->createdByUserId;
    m_customers->Update(c);
    tx.Commit();
    return c;
}

void CustomerService::DeleteCustomer(int64_t customerId)
{
    m_session->RequireStaff();
    DatabaseManager::Transaction tx(*m_db);
    if (!m_customers->FindById(customerId)) throw NotFoundError("Passenger not found.");
    if (m_customers->IsSelfOfAnyUser(customerId))
        throw ConflictError("This passenger belongs to a user account and cannot be deleted.");
    if (m_customers->HasReservations(customerId))
        throw ConflictError("This passenger has booking history and cannot be deleted.");
    m_customers->Remove(customerId);
    tx.Commit();
}

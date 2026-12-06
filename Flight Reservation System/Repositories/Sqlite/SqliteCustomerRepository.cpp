#include "pch.h"
#include "SqliteRepositories.h"

namespace
{
    constexpr const char* kCustomerCols =
        "SELECT c.id, c.first_name, c.last_name, c.email, c.phone_number, c.date_of_birth, c.created_at, c.created_by "
        "FROM Customers c ";

    Customer ReadCustomer(Statement& st)
    {
        Customer c;
        c.id = st.GetInt(0);
        c.firstName = st.GetText(1);
        c.lastName = st.GetText(2);
        c.email = st.GetText(3);
        c.phoneNumber = st.GetText(4);
        if (!st.IsNull(5)) c.dateOfBirth = static_cast<int32_t>(st.GetInt(5));
        c.createdAt = st.GetInt(6);
        c.createdByUserId = st.GetOptionalInt(7);
        return c;
    }

    std::vector<Customer> ReadCustomers(Statement& st)
    {
        std::vector<Customer> out;
        while (st.Step()) out.push_back(ReadCustomer(st));
        return out;
    }
}

int64_t SqliteCustomerRepository::Add(const Customer& c)
{
    auto st = m_db->Prepare(
        "INSERT INTO Customers (first_name, last_name, email, phone_number, date_of_birth, created_at, created_by) "
        "VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7)");
    st.BindText(1, c.firstName);
    st.BindText(2, c.lastName);
    st.BindText(3, c.email);
    st.BindText(4, c.phoneNumber);
    st.BindOptionalInt(5, c.dateOfBirth);
    st.BindInt(6, c.createdAt);
    st.BindOptionalInt(7, c.createdByUserId);
    st.Step();
    return m_db->LastInsertRowId();
}

bool SqliteCustomerRepository::Update(const Customer& c)
{
    auto st = m_db->Prepare(
        "UPDATE Customers SET first_name = ?2, last_name = ?3, email = ?4, phone_number = ?5, "
        "       date_of_birth = ?6 WHERE id = ?1");
    st.BindInt(1, c.id);
    st.BindText(2, c.firstName);
    st.BindText(3, c.lastName);
    st.BindText(4, c.email);
    st.BindText(5, c.phoneNumber);
    st.BindOptionalInt(6, c.dateOfBirth);
    st.Step();
    return m_db->Changes() > 0;
}

bool SqliteCustomerRepository::Remove(int64_t id)
{
    auto st = m_db->Prepare("DELETE FROM Customers WHERE id = ?1");
    st.BindInt(1, id);
    st.Step();
    return m_db->Changes() > 0;
}

std::optional<Customer> SqliteCustomerRepository::FindById(int64_t id)
{
    auto st = m_db->Prepare((std::string(kCustomerCols) + "WHERE c.id = ?1").c_str());
    st.BindInt(1, id);
    if (st.Step()) return ReadCustomer(st);
    return std::nullopt;
}

std::vector<Customer> SqliteCustomerRepository::Search(const std::string& keyword, int limit)
{
    auto st = m_db->Prepare((std::string(kCustomerCols) +
        "WHERE instr(lower(c.first_name || ' ' || c.last_name), lower(?1)) > 0 "
        "   OR instr(lower(c.email), lower(?1)) > 0 OR instr(c.phone_number, ?1) > 0 "
        "ORDER BY c.last_name, c.first_name LIMIT ?2").c_str());
    st.BindText(1, keyword);
    st.BindInt(2, limit);
    return ReadCustomers(st);
}

std::vector<Customer> SqliteCustomerRepository::FindSavedByUser(int64_t userId)
{
    auto st = m_db->Prepare((std::string(kCustomerCols) +
        "JOIN User_Customer_Save s ON s.customer_id = c.id WHERE s.user_id = ?1 "
        "ORDER BY c.last_name, c.first_name").c_str());
    st.BindInt(1, userId);
    return ReadCustomers(st);
}

void SqliteCustomerRepository::SaveForUser(int64_t userId, int64_t customerId)
{
    auto st = m_db->Prepare("INSERT OR IGNORE INTO User_Customer_Save (user_id, customer_id) VALUES (?1, ?2)");
    st.BindInt(1, userId);
    st.BindInt(2, customerId);
    st.Step();
}

bool SqliteCustomerRepository::UnsaveForUser(int64_t userId, int64_t customerId)
{
    auto st = m_db->Prepare("DELETE FROM User_Customer_Save WHERE user_id = ?1 AND customer_id = ?2");
    st.BindInt(1, userId);
    st.BindInt(2, customerId);
    st.Step();
    return m_db->Changes() > 0;
}

bool SqliteCustomerRepository::IsSavedByUser(int64_t userId, int64_t customerId)
{
    auto st = m_db->Prepare("SELECT 1 FROM User_Customer_Save WHERE user_id = ?1 AND customer_id = ?2");
    st.BindInt(1, userId);
    st.BindInt(2, customerId);
    return st.Step();
}

bool SqliteCustomerRepository::HasReservations(int64_t customerId)
{
    auto st = m_db->Prepare("SELECT 1 FROM Reservations WHERE customer_id = ?1 LIMIT 1");
    st.BindInt(1, customerId);
    return st.Step();
}

bool SqliteCustomerRepository::IsSelfOfAnyUser(int64_t customerId)
{
    auto st = m_db->Prepare("SELECT 1 FROM Users WHERE self_customer = ?1 LIMIT 1");
    st.BindInt(1, customerId);
    return st.Step();
}

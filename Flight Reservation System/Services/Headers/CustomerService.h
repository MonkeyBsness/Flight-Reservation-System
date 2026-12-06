#pragma once

#include "../../Common/Clock.h"
#include "../../Data/DatabaseManager.h"
#include "../../Repositories/ICustomerRepository.h"
#include "../../Repositories/IUserRepository.h"
#include "Dto.h"
#include "UserSession.h"

#include <memory>
#include <vector>

// Manages customer profiles, frequent-passenger lists, and staff customer records.
class CustomerService
{
public:
    CustomerService(std::shared_ptr<DatabaseManager> db,
                    std::shared_ptr<ICustomerRepository> customers,
                    std::shared_ptr<IUserRepository> users,
                    std::shared_ptr<UserSession> session,
                    std::shared_ptr<IClock> clock);

    Customer              GetMyProfile();
    Customer              UpdateMyProfile(const Customer& profile);
    std::vector<Customer> GetSavedPassengers();
    // Returns the signed-in user's own profile plus their saved frequent passengers.
    std::vector<Customer> GetBookablePassengers();
    bool                  CanSaveMorePassengers();
    Customer              AddPassenger(const Customer& passenger, bool saveAsFrequent);
    Customer              AddSavedPassenger(const Customer& passenger);
    Customer              UpdateSavedPassenger(const Customer& passenger);
    void                  RemoveSavedPassenger(int64_t customerId);

    std::vector<Customer> SearchCustomers(const std::string& keyword, int limit = 50);
    Customer              GetCustomer(int64_t customerId);
    Customer              CreateCustomer(const Customer& customer);
    Customer              UpdateCustomer(const Customer& customer);
    void                  DeleteCustomer(int64_t customerId);

    // Returns true if the current user is authorized to book or manage reservations for this customer.
    bool CanActFor(int64_t customerId);

private:
    std::shared_ptr<DatabaseManager>     m_db;
    std::shared_ptr<ICustomerRepository> m_customers;
    std::shared_ptr<IUserRepository>     m_users;
    std::shared_ptr<UserSession>         m_session;
    std::shared_ptr<IClock>              m_clock;
};

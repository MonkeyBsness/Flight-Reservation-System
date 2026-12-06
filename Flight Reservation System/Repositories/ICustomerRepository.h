#pragma once

#include "../Models/Customer.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// Persistence interface for passenger profiles and users' saved frequent-passenger lists.
class ICustomerRepository
{
public:
    virtual ~ICustomerRepository() = default;

    virtual int64_t                 Add(const Customer& customer) = 0;
    virtual bool                    Update(const Customer& customer) = 0;
    virtual bool                    Remove(int64_t id) = 0;
    virtual std::optional<Customer> FindById(int64_t id) = 0;
    virtual std::vector<Customer>   Search(const std::string& keyword, int limit) = 0;

    virtual std::vector<Customer> FindSavedByUser(int64_t userId) = 0;
    virtual void                  SaveForUser(int64_t userId, int64_t customerId) = 0;
    virtual bool                  UnsaveForUser(int64_t userId, int64_t customerId) = 0;
    virtual bool                  IsSavedByUser(int64_t userId, int64_t customerId) = 0;

    virtual bool HasReservations(int64_t customerId) = 0;
    // Returns true if this customer record is linked as a user's own profile.
    virtual bool IsSelfOfAnyUser(int64_t customerId) = 0;
};

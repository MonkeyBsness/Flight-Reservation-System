#pragma once

#include "../Models/User.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// Persistence interface for user accounts, credentials, and roles.
class IUserRepository
{
public:
    virtual ~IUserRepository() = default;

    virtual int64_t             Add(const User& user) = 0;
    virtual std::optional<User> FindById(int64_t id) = 0;
    virtual std::optional<User> FindByUsername(const std::string& username) = 0;
    virtual bool                UsernameExists(const std::string& username) = 0;
    virtual std::vector<User>   GetAll() = 0;
    // Counts enabled accounts with the given role (used to prevent removing the last admin).
    virtual int                 CountActiveByRole(UserRole role) = 0;

    virtual void UpdatePassword(int64_t id, const std::string& hash, const std::string& salt) = 0;
    virtual void UpdateRole(int64_t id, UserRole role) = 0;
    virtual void SetActive(int64_t id, bool active) = 0;
};

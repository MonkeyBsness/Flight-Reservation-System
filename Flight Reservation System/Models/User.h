#pragma once

#include "Enums.h"

#include <cstdint>
#include <string>

// System account with credentials, role, and linked passenger profile.
class User
{
public:
    int64_t     id = 0;
    std::string username;
    std::string passwordHash;
    std::string salt;
    UserRole    role = UserRole::Customer;
    int64_t     selfCustomerId = 0;
    bool        isActive = true;
    int64_t     createdAt = 0;
};

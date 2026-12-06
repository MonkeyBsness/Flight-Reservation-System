#pragma once

#include <cstdint>
#include <optional>
#include <string>

// Passenger profile; may belong to a user account or represent a third-party traveler.
class Customer
{
public:
    int64_t                id = 0;
    std::string            firstName;
    std::string            lastName;
    std::string            email;
    std::string            phoneNumber;
    std::optional<int32_t> dateOfBirth;
    int64_t                createdAt = 0;
    std::optional<int64_t> createdByUserId;

    std::string FullName() const { return firstName + " " + lastName; }
};

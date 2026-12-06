#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace Crypto
{
    std::array<uint8_t, 32> Sha256(const uint8_t* data, size_t len);
    std::vector<uint8_t>    Pbkdf2Sha256(const std::string& password, const std::vector<uint8_t>& salt,
                                         uint32_t iterations, size_t keyLen);
    std::vector<uint8_t>    RandomBytes(size_t n);
    std::string             ToHex(const uint8_t* data, size_t len);
    std::vector<uint8_t>    FromHex(const std::string& hex);
}

// Salted PBKDF2-HMAC-SHA256 password hashing and verification.
class PasswordHasher
{
public:
    struct Hashed
    {
        std::string hash;
        std::string salt;
    };

    static constexpr uint32_t kIterations = 20000;

    static Hashed Hash(const std::string& password);
    static bool   Verify(const std::string& password, const std::string& storedHash, const std::string& saltHex);
};

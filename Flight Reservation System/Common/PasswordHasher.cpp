#include "pch.h"
#include "PasswordHasher.h"

#include <cstring>
#include <random>
#include <stdexcept>

namespace
{
    constexpr uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };

    inline uint32_t Rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

    class Sha256Ctx
    {
    public:
        void Update(const uint8_t* data, size_t len)
        {
            for (size_t i = 0; i < len; ++i)
            {
                m_buf[m_bufLen++] = data[i];
                if (m_bufLen == 64) { Transform(); m_bufLen = 0; }
            }
            m_totalLen += len;
        }

        std::array<uint8_t, 32> Final()
        {
            uint64_t bitLen = m_totalLen * 8;
            uint8_t pad = 0x80;
            Update(&pad, 1);
            uint8_t zero = 0;
            while (m_bufLen != 56) Update(&zero, 1);
            uint8_t lenBytes[8];
            for (int i = 0; i < 8; ++i) lenBytes[i] = static_cast<uint8_t>(bitLen >> (56 - 8 * i));
            Update(lenBytes, 8);

            std::array<uint8_t, 32> out{};
            for (int i = 0; i < 8; ++i)
                for (int j = 0; j < 4; ++j)
                    out[i * 4 + j] = static_cast<uint8_t>(m_h[i] >> (24 - 8 * j));
            return out;
        }

    private:
        void Transform()
        {
            uint32_t w[64];
            for (int i = 0; i < 16; ++i)
                w[i] = (uint32_t(m_buf[i * 4]) << 24) | (uint32_t(m_buf[i * 4 + 1]) << 16) |
                       (uint32_t(m_buf[i * 4 + 2]) << 8) | uint32_t(m_buf[i * 4 + 3]);
            for (int i = 16; i < 64; ++i)
            {
                uint32_t s0 = Rotr(w[i - 15], 7) ^ Rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
                uint32_t s1 = Rotr(w[i - 2], 17) ^ Rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
                w[i] = w[i - 16] + s0 + w[i - 7] + s1;
            }
            uint32_t a = m_h[0], b = m_h[1], c = m_h[2], d = m_h[3],
                     e = m_h[4], f = m_h[5], g = m_h[6], h = m_h[7];
            for (int i = 0; i < 64; ++i)
            {
                uint32_t S1 = Rotr(e, 6) ^ Rotr(e, 11) ^ Rotr(e, 25);
                uint32_t ch = (e & f) ^ (~e & g);
                uint32_t t1 = h + S1 + ch + K[i] + w[i];
                uint32_t S0 = Rotr(a, 2) ^ Rotr(a, 13) ^ Rotr(a, 22);
                uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
                uint32_t t2 = S0 + maj;
                h = g; g = f; f = e; e = d + t1;
                d = c; c = b; b = a; a = t1 + t2;
            }
            m_h[0] += a; m_h[1] += b; m_h[2] += c; m_h[3] += d;
            m_h[4] += e; m_h[5] += f; m_h[6] += g; m_h[7] += h;
        }

        uint32_t m_h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                            0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
        uint8_t  m_buf[64]{};
        size_t   m_bufLen = 0;
        uint64_t m_totalLen = 0;
    };

    class HmacSha256
    {
    public:
        explicit HmacSha256(const std::string& key)
        {
            uint8_t k[64]{};
            if (key.size() > 64)
            {
                auto d = Crypto::Sha256(reinterpret_cast<const uint8_t*>(key.data()), key.size());
                std::memcpy(k, d.data(), d.size());
            }
            else
            {
                std::memcpy(k, key.data(), key.size());
            }
            uint8_t ipad[64], opad[64];
            for (int i = 0; i < 64; ++i) { ipad[i] = k[i] ^ 0x36; opad[i] = k[i] ^ 0x5c; }
            m_inner.Update(ipad, 64);
            m_outer.Update(opad, 64);
        }

        std::array<uint8_t, 32> Compute(const uint8_t* data, size_t len) const
        {
            Sha256Ctx inner = m_inner;
            inner.Update(data, len);
            auto ih = inner.Final();
            Sha256Ctx outer = m_outer;
            outer.Update(ih.data(), ih.size());
            return outer.Final();
        }

    private:
        Sha256Ctx m_inner, m_outer;
    };

    bool ConstantTimeEquals(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b)
    {
        if (a.size() != b.size()) return false;
        uint8_t diff = 0;
        for (size_t i = 0; i < a.size(); ++i) diff |= a[i] ^ b[i];
        return diff == 0;
    }
}

namespace Crypto
{
    std::array<uint8_t, 32> Sha256(const uint8_t* data, size_t len)
    {
        Sha256Ctx ctx;
        ctx.Update(data, len);
        return ctx.Final();
    }

    std::vector<uint8_t> Pbkdf2Sha256(const std::string& password, const std::vector<uint8_t>& salt,
                                      uint32_t iterations, size_t keyLen)
    {
        HmacSha256 prf(password);
        std::vector<uint8_t> out;
        for (uint32_t block = 1; out.size() < keyLen; ++block)
        {
            std::vector<uint8_t> msg(salt);
            msg.push_back(static_cast<uint8_t>(block >> 24));
            msg.push_back(static_cast<uint8_t>(block >> 16));
            msg.push_back(static_cast<uint8_t>(block >> 8));
            msg.push_back(static_cast<uint8_t>(block));
            auto u = prf.Compute(msg.data(), msg.size());
            auto t = u;
            for (uint32_t i = 1; i < iterations; ++i)
            {
                u = prf.Compute(u.data(), u.size());
                for (size_t j = 0; j < t.size(); ++j) t[j] ^= u[j];
            }
            for (size_t j = 0; j < t.size() && out.size() < keyLen; ++j) out.push_back(t[j]);
        }
        return out;
    }

    std::vector<uint8_t> RandomBytes(size_t n)
    {
        std::random_device rd;
        std::vector<uint8_t> out(n);
        for (auto& b : out) b = static_cast<uint8_t>(rd() & 0xFF);
        return out;
    }

    std::string ToHex(const uint8_t* data, size_t len)
    {
        static const char* kHex = "0123456789abcdef";
        std::string s;
        s.reserve(len * 2);
        for (size_t i = 0; i < len; ++i)
        {
            s += kHex[data[i] >> 4];
            s += kHex[data[i] & 0xF];
        }
        return s;
    }

    std::vector<uint8_t> FromHex(const std::string& hex)
    {
        auto nibble = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        };
        if (hex.size() % 2 != 0) return {};
        std::vector<uint8_t> out(hex.size() / 2);
        for (size_t i = 0; i < out.size(); ++i)
        {
            int hi = nibble(hex[2 * i]), lo = nibble(hex[2 * i + 1]);
            if (hi < 0 || lo < 0) return {};
            out[i] = static_cast<uint8_t>((hi << 4) | lo);
        }
        return out;
    }
}

PasswordHasher::Hashed PasswordHasher::Hash(const std::string& password)
{
    auto salt = Crypto::RandomBytes(16);
    auto key = Crypto::Pbkdf2Sha256(password, salt, kIterations, 32);
    Hashed h;
    h.hash = "pbkdf2-sha256$" + std::to_string(kIterations) + "$" + Crypto::ToHex(key.data(), key.size());
    h.salt = Crypto::ToHex(salt.data(), salt.size());
    return h;
}

bool PasswordHasher::Verify(const std::string& password, const std::string& storedHash, const std::string& saltHex)
{
    const std::string prefix = "pbkdf2-sha256$";
    if (storedHash.compare(0, prefix.size(), prefix) != 0) return false;
    auto sep = storedHash.find('$', prefix.size());
    if (sep == std::string::npos) return false;

    uint32_t iterations = 0;
    try { iterations = static_cast<uint32_t>(std::stoul(storedHash.substr(prefix.size(), sep - prefix.size()))); }
    catch (...) { return false; }
    if (iterations == 0) return false;

    auto expected = Crypto::FromHex(storedHash.substr(sep + 1));
    auto salt = Crypto::FromHex(saltHex);
    if (expected.empty() || salt.empty()) return false;

    auto actual = Crypto::Pbkdf2Sha256(password, salt, iterations, expected.size());
    return ConstantTimeEquals(actual, expected);
}

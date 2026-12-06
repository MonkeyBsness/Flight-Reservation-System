#pragma once

#include "../../Common/Clock.h"
#include "../../Common/Errors.h"
#include "../../Models/Customer.h"

#include <cctype>
#include <string>

namespace Validation
{
    inline std::string Trim(const std::string& s)
    {
        size_t b = 0, e = s.size();
        while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
        while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
        return s.substr(b, e - b);
    }

    inline std::string ToUpper(std::string s)
    {
        for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        return s;
    }

    inline bool IsAlpha(const std::string& s)
    {
        if (s.empty()) return false;
        for (char c : s)
            if (!std::isalpha(static_cast<unsigned char>(c))) return false;
        return true;
    }

    inline bool IsEmail(const std::string& s)
    {
        auto at = s.find('@');
        if (at == std::string::npos || at == 0 || s.find('@', at + 1) != std::string::npos) return false;
        auto dot = s.find('.', at + 2);
        return dot != std::string::npos && dot + 1 < s.size() && s.find(' ') == std::string::npos;
    }

    inline bool IsPhone(const std::string& s)
    {
        int digits = 0;
        for (char c : s)
        {
            if (std::isdigit(static_cast<unsigned char>(c))) ++digits;
            else if (c != ' ' && c != '-' && c != '+' && c != '(' && c != ')') return false;
        }
        return digits >= 7 && digits <= 15;
    }

    // Trims and validates customer fields, throwing ValidationError on invalid input.
    inline Customer NormalizeCustomer(const Customer& input, const IClock& clock)
    {
        Customer c = input;
        c.firstName = Trim(c.firstName);
        c.lastName = Trim(c.lastName);
        c.email = Trim(c.email);
        c.phoneNumber = Trim(c.phoneNumber);

        if (c.firstName.empty() || c.lastName.empty())
            throw ValidationError("First name and last name are required.");
        if (c.firstName.size() > 50 || c.lastName.size() > 50)
            throw ValidationError("Names must be at most 50 characters.");
        if (!c.email.empty() && !IsEmail(c.email))
            throw ValidationError("Please enter a valid email address.");
        if (!c.phoneNumber.empty() && !IsPhone(c.phoneNumber))
            throw ValidationError("Please enter a valid phone number.");
        if (c.dateOfBirth)
        {
            if (!DateUtil::IsValid(*c.dateOfBirth) || *c.dateOfBirth > clock.TodayLocal())
                throw ValidationError("Please enter a valid date of birth.");
        }
        return c;
    }
}

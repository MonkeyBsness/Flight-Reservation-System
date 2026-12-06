#pragma once

#include <cstdint>
#include <string>

class Promotion
{
public:
    int64_t     id = 0;
    std::string title;
    std::string description;
    int         discountPercent = 0;
    bool        isActive = true;
};

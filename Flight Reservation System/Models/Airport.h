#pragma once

#include <string>

class Airport
{
public:
    std::string code;
    std::string name;
    std::string city;
    std::string country;
    int         utcOffsetMinutes = 0;

    std::string DisplayName() const { return city + " (" + code + ")"; }
};

class Airline
{
public:
    std::string code;
    std::string name;
};

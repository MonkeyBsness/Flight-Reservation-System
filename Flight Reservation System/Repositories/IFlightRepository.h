#pragma once

#include "../Models/Flight.h"
#include <vector>
#include <optional>

class IFlightRepository
{
public:
    virtual ~IFlightRepository() = default;

    virtual int64_t Add() = 0;
    /**
     * Find avaliable flights from departure to destination airport.
     * 
     */
    virtual std::optional<std::vector<Flight>> Find();

    virtual std::optional<std::vector<Flight>> FindByAirline();

    virtual bool Update() = 0;
    virtual bool Remove() = 0;
};
#pragma once

#include "../Models/AircraftType.h"
#include "../Models/Airport.h"

#include <optional>
#include <string>
#include <vector>

// Persistence interface for airports.
class IAirportRepository
{
public:
    virtual ~IAirportRepository() = default;

    virtual std::vector<Airport>   GetAll() = 0;
    virtual std::optional<Airport> FindByCode(const std::string& code) = 0;
    virtual std::vector<Airport>   Search(const std::string& keyword, int limit) = 0;
    virtual std::vector<Airport>   FindByCodes(const std::vector<std::string>& codes) = 0;

    virtual void Add(const Airport& airport) = 0;
    virtual bool Update(const Airport& airport) = 0;
    virtual bool Remove(const std::string& code) = 0;
    // Returns true if any flight schedule references this airport code.
    virtual bool IsInUse(const std::string& code) = 0;
};

// Persistence interface for airlines.
class IAirlineRepository
{
public:
    virtual ~IAirlineRepository() = default;

    virtual std::vector<Airline>   GetAll() = 0;
    virtual std::optional<Airline> FindByCode(const std::string& code) = 0;
    virtual void Add(const Airline& airline) = 0;
    virtual bool Update(const Airline& airline) = 0;
    virtual bool Remove(const std::string& code) = 0;
    virtual bool IsInUse(const std::string& code) = 0;
};

// Persistence interface for aircraft models and their cabin layouts.
class IAircraftTypeRepository
{
public:
    virtual ~IAircraftTypeRepository() = default;

    virtual std::vector<AircraftType>   GetAll() = 0;
    virtual std::optional<AircraftType> FindByCode(const std::string& code) = 0;
    virtual void Add(const AircraftType& type) = 0;
    virtual bool Update(const AircraftType& type) = 0;
    virtual bool Remove(const std::string& code) = 0;
    virtual bool IsInUse(const std::string& code) = 0;
};

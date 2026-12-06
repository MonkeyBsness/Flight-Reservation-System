#pragma once

#include "../../Models/Enums.h"
#include "../../Models/Flight.h"

#include <cstdint>

// Strategy interface for computing ticket fares in cents.
class IPricingPolicy
{
public:
    virtual ~IPricingPolicy() = default;
    virtual int64_t FareFor(const Flight& flight, SeatClass seatClass, int32_t date) const = 0;
};

// Default pricing policy applying fixed cabin-class multipliers to the base fare.
class StandardPricingPolicy : public IPricingPolicy
{
public:
    int64_t FareFor(const Flight& flight, SeatClass seatClass, int32_t ) const override
    {
        int tenths = 10;
        switch (seatClass)
        {
        case SeatClass::Economy:        tenths = 10; break;
        case SeatClass::PremiumEconomy: tenths = 16; break;
        case SeatClass::Business:       tenths = 30; break;
        case SeatClass::First:          tenths = 50; break;
        }
        return flight.baseFareCents * tenths / 10;
    }
};

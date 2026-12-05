#pragma once

#include "../Models/Reservation.h"
#include <vector>

class IReservationRepository
{
public:
    virtual ~IReservationRepository() = default;

    virtual int64_t Add() = 0;
    virtual std::vector<Reservation> Find();

    virtual bool Update() = 0;
    virtual bool Remove() = 0;
};
#pragma once

#include "../Models/Payment.h"
#include <vector>

class IPaymentRepository
{
public:
    virtual ~IPaymentRepository() = default;

    virtual int64_t Add() = 0;
    virtual std::vector<Payment> Find();

    virtual bool Update() = 0;
    virtual bool Remove() = 0;
};
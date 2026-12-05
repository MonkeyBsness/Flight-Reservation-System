#pragma once

#include "../Models/Customer.h"
#include <vector>

class ICustomerRepository
{
public:
    virtual ~ICustomerRepository() = default;

    virtual int64_t Add() = 0;
    virtual std::vector<Customer> Find();

    virtual bool Update() = 0;
    virtual bool Remove() = 0;
};
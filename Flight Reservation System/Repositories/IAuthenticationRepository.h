#pragma once

#include <vector>
#include <optional>

class IAuthenticationRepository
{
public:
    virtual ~IAuthenticationRepository() = default;

    virtual void CreateUser() = 0;
    virtual bool VerifyUser() = 0;
    virtual void UpdatePassword() = 0;
    virtual bool CheckUsername() = 0;
    
};
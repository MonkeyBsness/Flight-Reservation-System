#include "pch.h"
#include "Headers/UserSession.h"
#include "../Common/Errors.h"

UserInfo UserSession::RequireUser() const
{
    auto u = CurrentUser();
    if (!u) throw UnauthorizedError("Please sign in first.");
    return *u;
}

UserInfo UserSession::RequireRole(std::initializer_list<UserRole> roles) const
{
    auto u = RequireUser();
    for (auto r : roles)
        if (u.role == r) return u;
    throw ForbiddenError("You do not have permission to perform this action.");
}

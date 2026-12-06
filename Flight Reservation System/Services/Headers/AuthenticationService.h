#pragma once

#include "../../Common/Clock.h"
#include "../../Data/DatabaseManager.h"
#include "../../Repositories/ICustomerRepository.h"
#include "../../Repositories/IUserRepository.h"
#include "Dto.h"
#include "UserSession.h"

#include <memory>
#include <vector>

// Handles user registration, login/logout, password changes, and admin account management.
class AuthenticationService
{
public:
    AuthenticationService(std::shared_ptr<DatabaseManager> db,
                          std::shared_ptr<IUserRepository> users,
                          std::shared_ptr<ICustomerRepository> customers,
                          std::shared_ptr<UserSession> session,
                          std::shared_ptr<IClock> clock);

    // Registers a new customer account, creates its linked profile, and signs the user in.
    UserInfo Register(const RegisterRequest& request);

    // Verifies credentials and starts a session for the authenticated user.
    UserInfo Login(const std::string& username, const std::string& password);
    void     Logout();

    void ChangePassword(const std::string& currentPassword, const std::string& newPassword);

    bool IsUsernameAvailable(const std::string& username);

    // Admin-only: creates a user account with the specified role.
    UserInfo              CreateUser(const RegisterRequest& request, UserRole role);
    std::vector<UserInfo> GetAllUsers();
    void                  SetUserRole(int64_t userId, UserRole role);
    void                  SetUserActive(int64_t userId, bool active);
    void                  ResetPassword(int64_t userId, const std::string& newPassword);

    static UserInfo ToInfo(const User& u);

private:
    UserInfo CreateUserInternal(const RegisterRequest& request, UserRole role);
    void     EnsureNotLastAdmin(const User& target);

    std::shared_ptr<DatabaseManager>     m_db;
    std::shared_ptr<IUserRepository>     m_users;
    std::shared_ptr<ICustomerRepository> m_customers;
    std::shared_ptr<UserSession>         m_session;
    std::shared_ptr<IClock>              m_clock;
};

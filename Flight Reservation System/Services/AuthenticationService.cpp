#include "pch.h"
#include "Headers/AuthenticationService.h"
#include "Headers/Validation.h"
#include "../Common/PasswordHasher.h"

#include <cctype>

namespace
{
    void ValidateUsername(const std::string& username)
    {
        if (username.size() < 3 || username.size() > 32)
            throw ValidationError("Username must be 3-32 characters.");
        for (char c : username)
        {
            if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '.' && c != '-')
                throw ValidationError("Username may only contain letters, digits, '.', '_' and '-'.");
        }
    }

    void ValidatePassword(const std::string& password)
    {
        if (password.size() < 6 || password.size() > 128)
            throw ValidationError("Password must be 6-128 characters.");
    }
}

AuthenticationService::AuthenticationService(std::shared_ptr<DatabaseManager> db,
                                             std::shared_ptr<IUserRepository> users,
                                             std::shared_ptr<ICustomerRepository> customers,
                                             std::shared_ptr<UserSession> session,
                                             std::shared_ptr<IClock> clock)
    : m_db(std::move(db)), m_users(std::move(users)), m_customers(std::move(customers)),
      m_session(std::move(session)), m_clock(std::move(clock))
{
}

UserInfo AuthenticationService::ToInfo(const User& u)
{
    UserInfo info;
    info.id = u.id;
    info.username = u.username;
    info.role = u.role;
    info.selfCustomerId = u.selfCustomerId;
    info.isActive = u.isActive;
    info.createdAt = u.createdAt;
    return info;
}

UserInfo AuthenticationService::CreateUserInternal(const RegisterRequest& request, UserRole role)
{
    std::string username = Validation::Trim(request.username);
    ValidateUsername(username);
    ValidatePassword(request.password);

    Customer self;
    self.firstName = request.firstName;
    self.lastName = request.lastName;
    self.email = request.email;
    self.phoneNumber = request.phoneNumber;
    self.dateOfBirth = request.dateOfBirth;
    self = Validation::NormalizeCustomer(self, *m_clock);
    if (self.email.empty())
        throw ValidationError("Email is required.");
    self.createdAt = m_clock->NowUnix();

    auto hashed = PasswordHasher::Hash(request.password);

    DatabaseManager::Transaction tx(*m_db);
    if (m_users->UsernameExists(username))
        throw ConflictError("The username \"" + username + "\" is already taken.");

    self.id = m_customers->Add(self);

    User user;
    user.username = username;
    user.passwordHash = hashed.hash;
    user.salt = hashed.salt;
    user.role = role;
    user.selfCustomerId = self.id;
    user.isActive = true;
    user.createdAt = m_clock->NowUnix();
    user.id = m_users->Add(user);
    tx.Commit();
    return ToInfo(user);
}

UserInfo AuthenticationService::Register(const RegisterRequest& request)
{
    auto info = CreateUserInternal(request, UserRole::Customer);
    m_session->SignIn(info);
    return info;
}

UserInfo AuthenticationService::Login(const std::string& username, const std::string& password)
{
    std::optional<User> user;
    {
        auto lock = m_db->Lock();
        user = m_users->FindByUsername(Validation::Trim(username));
    }
    if (!user || !PasswordHasher::Verify(password, user->passwordHash, user->salt))
        throw UnauthorizedError("Incorrect username or password.");
    if (!user->isActive)
        throw UnauthorizedError("This account has been disabled. Please contact an administrator.");

    auto info = ToInfo(*user);
    m_session->SignIn(info);
    return info;
}

void AuthenticationService::Logout()
{
    m_session->SignOut();
}

void AuthenticationService::ChangePassword(const std::string& currentPassword, const std::string& newPassword)
{
    auto me = m_session->RequireUser();
    ValidatePassword(newPassword);

    std::optional<User> user;
    {
        auto lock = m_db->Lock();
        user = m_users->FindById(me.id);
    }
    if (!user || !PasswordHasher::Verify(currentPassword, user->passwordHash, user->salt))
        throw UnauthorizedError("The current password is incorrect.");

    auto hashed = PasswordHasher::Hash(newPassword);
    DatabaseManager::Transaction tx(*m_db);
    m_users->UpdatePassword(me.id, hashed.hash, hashed.salt);
    tx.Commit();
}

bool AuthenticationService::IsUsernameAvailable(const std::string& username)
{
    auto lock = m_db->Lock();
    return !m_users->UsernameExists(Validation::Trim(username));
}

UserInfo AuthenticationService::CreateUser(const RegisterRequest& request, UserRole role)
{
    m_session->RequireAdmin();
    return CreateUserInternal(request, role);
}

std::vector<UserInfo> AuthenticationService::GetAllUsers()
{
    m_session->RequireAdmin();
    auto lock = m_db->Lock();
    std::vector<UserInfo> out;
    for (const auto& u : m_users->GetAll()) out.push_back(ToInfo(u));
    return out;
}

void AuthenticationService::EnsureNotLastAdmin(const User& target)
{
    if (target.role == UserRole::Admin && target.isActive && m_users->CountActiveByRole(UserRole::Admin) <= 1)
        throw ConflictError("The system must keep at least one active administrator.");
}

void AuthenticationService::SetUserRole(int64_t userId, UserRole role)
{
    m_session->RequireAdmin();
    DatabaseManager::Transaction tx(*m_db);
    auto user = m_users->FindById(userId);
    if (!user) throw NotFoundError("User not found.");
    if (user->role == role) return;
    EnsureNotLastAdmin(*user);
    m_users->UpdateRole(userId, role);
    tx.Commit();
}

void AuthenticationService::SetUserActive(int64_t userId, bool active)
{
    auto me = m_session->RequireAdmin();
    if (userId == me.id && !active)
        throw ConflictError("You cannot disable your own account.");
    DatabaseManager::Transaction tx(*m_db);
    auto user = m_users->FindById(userId);
    if (!user) throw NotFoundError("User not found.");
    if (!active) EnsureNotLastAdmin(*user);
    m_users->SetActive(userId, active);
    tx.Commit();
}

void AuthenticationService::ResetPassword(int64_t userId, const std::string& newPassword)
{
    m_session->RequireAdmin();
    ValidatePassword(newPassword);
    auto hashed = PasswordHasher::Hash(newPassword);
    DatabaseManager::Transaction tx(*m_db);
    if (!m_users->FindById(userId)) throw NotFoundError("User not found.");
    m_users->UpdatePassword(userId, hashed.hash, hashed.salt);
    tx.Commit();
}

#pragma once

#include "Dto.h"

#include <functional>
#include <initializer_list>
#include <map>
#include <mutex>
#include <optional>

// Thread-safe holder for the signed-in user, role guards, and session change listeners.
class UserSession
{
public:
    using Listener = std::function<void(const std::optional<UserInfo>&)>;

    void SignIn(const UserInfo& user)
    {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_user = user;
        }
        Notify();
    }

    void SignOut()
    {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_user.reset();
        }
        Notify();
    }

    bool IsSignedIn() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_user.has_value();
    }

    std::optional<UserInfo> CurrentUser() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_user;
    }

    // Returns the signed-in user or throws if not authenticated.
    UserInfo RequireUser() const;
    // Verifies the signed-in user has one of the allowed roles.
    UserInfo RequireRole(std::initializer_list<UserRole> roles) const;
    UserInfo RequireStaff() const { return RequireRole({ UserRole::Agent, UserRole::Admin }); }
    UserInfo RequireAdmin() const { return RequireRole({ UserRole::Admin }); }

    bool IsStaff() const
    {
        auto u = CurrentUser();
        return u && (u->role == UserRole::Agent || u->role == UserRole::Admin);
    }

    // Registers a callback invoked on sign-in/sign-out and returns an unsubscribe token.
    int Subscribe(Listener listener)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        int token = ++m_nextToken;
        m_listeners[token] = std::move(listener);
        return token;
    }

    void Unsubscribe(int token)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_listeners.erase(token);
    }

private:
    void Notify()
    {
        std::optional<UserInfo> user;
        std::map<int, Listener> listeners;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            user = m_user;
            listeners = m_listeners;
        }
        for (auto& [token, l] : listeners)
            if (l) l(user);
    }

    mutable std::mutex      m_mutex;
    std::optional<UserInfo> m_user;
    std::map<int, Listener> m_listeners;
    int                     m_nextToken = 0;
};

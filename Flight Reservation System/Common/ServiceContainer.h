#pragma once
#include <any>
#include <functional>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>

// Lightweight thread-safe dependency injection container (singleton and transient lifetimes).
class ServiceContainer
{
public:
    template <typename TService, typename TFactory>
    void RegisterSingleton(TFactory factory)
    {
        Register<TService>(Lifetime::Singleton, std::move(factory));
    }

    template <typename TService, typename TFactory>
    void RegisterTransient(TFactory factory)
    {
        Register<TService>(Lifetime::Transient, std::move(factory));
    }

    // Returns an instance of TService, constructing it lazily for singletons.
    template <typename TService>
    std::shared_ptr<TService> Resolve()
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        auto it = m_entries.find(std::type_index(typeid(TService)));
        if (it == m_entries.end())
            throw std::runtime_error(std::string("Service not registered: ") + typeid(TService).name());

        Entry& entry = it->second;
        if (entry.lifetime == Lifetime::Singleton)
        {
            if (!entry.instance.has_value())
                entry.instance = entry.factory(*this);
            return std::any_cast<std::shared_ptr<TService>>(entry.instance);
        }
        return std::any_cast<std::shared_ptr<TService>>(entry.factory(*this));
    }

private:
    enum class Lifetime { Singleton, Transient };

    struct Entry
    {
        Lifetime lifetime{};
        std::function<std::any(ServiceContainer&)> factory;
        std::any instance;
    };

    template <typename TService, typename TFactory>
    void Register(Lifetime lifetime, TFactory factory)
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        Entry entry;
        entry.lifetime = lifetime;
        entry.factory = [f = std::move(factory)](ServiceContainer& c) -> std::any {
            std::shared_ptr<TService> obj = f(c);
            return obj;
        };
        m_entries[std::type_index(typeid(TService))] = std::move(entry);
    }

    std::unordered_map<std::type_index, Entry> m_entries;
    std::recursive_mutex m_mutex;
};

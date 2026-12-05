// ServiceContainer.h
#pragma once
#include <any>
#include <functional>
#include <memory>
#include <stdexcept>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>

class ServiceContainer
{
public:
    // 单例：第一次 Resolve 时创建，之后每次返回同一个实例
    template <typename TService, typename TFactory>
    void RegisterSingleton(TFactory factory)
    {
        Register<TService>(Lifetime::Singleton, std::move(factory));
    }

    // 瞬时：每次 Resolve 都创建一个新实例
    template <typename TService, typename TFactory>
    void RegisterTransient(TFactory factory)
    {
        Register<TService>(Lifetime::Transient, std::move(factory));
    }

    template <typename TService>
    std::shared_ptr<TService> Resolve()
    {
        auto it = m_entries.find(std::type_index(typeid(TService)));
        if (it == m_entries.end())
            throw std::runtime_error("服务未注册");

        Entry& entry = it->second;
        if (entry.lifetime == Lifetime::Singleton)
        {
            if (!entry.instance.has_value())          // 只在第一次请求时创建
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
        std::function<std::any(ServiceContainer&)> factory;  // 创建对象的方法
        std::any instance;                                   // 仅 Singleton 使用
    };

    template <typename TService, typename TFactory>
    void Register(Lifetime lifetime, TFactory factory)
    {
        Entry entry;
        entry.lifetime = lifetime;
        // 把具体类型（如 SQLiteFlightRepository）转换成注册时的接口类型（如 IFlightRepository）
        entry.factory = [f = std::move(factory)](ServiceContainer& c) -> std::any {
            std::shared_ptr<TService> obj = f(c);
            return obj;
        };
        m_entries[std::type_index(typeid(TService))] = std::move(entry);
    }

    std::unordered_map<std::type_index, Entry> m_entries;
};
#pragma once

#include "Clock.h"
#include "ServiceContainer.h"

#include <memory>
#include <string>

// Global composition root that initializes the database and resolves backend services.
class AppHost
{
public:
    // Opens/migrates the database and registers all repositories and services.
    static void Initialize(const std::string& databasePath,
                           std::shared_ptr<IClock> clock = nullptr,
                           bool seedSampleData = true);
    static void Shutdown();
    static bool IsInitialized();

    static ServiceContainer& Container();

    // Resolves a registered service instance by type.
    template <typename TService>
    static std::shared_ptr<TService> Get() { return Container().Resolve<TService>(); }

    static void RegisterServices(ServiceContainer& container, const std::string& databasePath,
                                 std::shared_ptr<IClock> clock, bool seedSampleData);

private:
    static std::unique_ptr<ServiceContainer>& Instance();
};

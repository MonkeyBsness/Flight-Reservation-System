#include "pch.h"
#include "AppHost.h"

#include "../Data/DatabaseInitializer.h"
#include "../Data/DatabaseManager.h"
#include "../Repositories/Sqlite/SqliteRepositories.h"
#include "../Services/Headers/AuthenticationService.h"
#include "../Services/Headers/BookingService.h"
#include "../Services/Headers/CustomerService.h"
#include "../Services/Headers/FlightManagementService.h"
#include "../Services/Headers/FlightService.h"
#include "../Services/Headers/PaymentService.h"
#include "../Services/Headers/PricingPolicy.h"
#include "../Services/Headers/PromotionService.h"
#include "../Services/Headers/SupportService.h"
#include "../Services/Headers/UserSession.h"

#include <stdexcept>

std::unique_ptr<ServiceContainer>& AppHost::Instance()
{
    static std::unique_ptr<ServiceContainer> instance;
    return instance;
}

void AppHost::Initialize(const std::string& databasePath, std::shared_ptr<IClock> clock, bool seedSampleData)
{
    auto container = std::make_unique<ServiceContainer>();
    RegisterServices(*container, databasePath, std::move(clock), seedSampleData);
    Instance() = std::move(container);
}

void AppHost::Shutdown()
{
    Instance().reset();
}

bool AppHost::IsInitialized()
{
    return Instance() != nullptr;
}

ServiceContainer& AppHost::Container()
{
    auto& c = Instance();
    if (!c) throw std::logic_error("AppHost::Initialize must be called before resolving services.");
    return *c;
}

void AppHost::RegisterServices(ServiceContainer& c, const std::string& databasePath,
                               std::shared_ptr<IClock> clock, bool seedSampleData)
{
    if (!clock) clock = std::make_shared<SystemClock>();

    auto db = std::make_shared<DatabaseManager>(databasePath);
    DatabaseInitializer::Initialize(*db, *clock, seedSampleData);

    c.RegisterSingleton<IClock>([clock](ServiceContainer&) { return clock; });
    c.RegisterSingleton<DatabaseManager>([db](ServiceContainer&) { return db; });
    c.RegisterSingleton<UserSession>([](ServiceContainer&) { return std::make_shared<UserSession>(); });
    c.RegisterSingleton<IPricingPolicy>([](ServiceContainer&) { return std::make_shared<StandardPricingPolicy>(); });

    c.RegisterSingleton<IAirportRepository>([](ServiceContainer& s) {
        return std::make_shared<SqliteAirportRepository>(s.Resolve<DatabaseManager>()); });
    c.RegisterSingleton<IAirlineRepository>([](ServiceContainer& s) {
        return std::make_shared<SqliteAirlineRepository>(s.Resolve<DatabaseManager>()); });
    c.RegisterSingleton<IAircraftTypeRepository>([](ServiceContainer& s) {
        return std::make_shared<SqliteAircraftTypeRepository>(s.Resolve<DatabaseManager>()); });
    c.RegisterSingleton<IFlightRepository>([](ServiceContainer& s) {
        return std::make_shared<SqliteFlightRepository>(s.Resolve<DatabaseManager>()); });
    c.RegisterSingleton<IReservationRepository>([](ServiceContainer& s) {
        return std::make_shared<SqliteReservationRepository>(s.Resolve<DatabaseManager>()); });
    c.RegisterSingleton<ICustomerRepository>([](ServiceContainer& s) {
        return std::make_shared<SqliteCustomerRepository>(s.Resolve<DatabaseManager>()); });
    c.RegisterSingleton<IUserRepository>([](ServiceContainer& s) {
        return std::make_shared<SqliteUserRepository>(s.Resolve<DatabaseManager>()); });
    c.RegisterSingleton<IPaymentRepository>([](ServiceContainer& s) {
        return std::make_shared<SqlitePaymentRepository>(s.Resolve<DatabaseManager>()); });
    c.RegisterSingleton<IPromotionRepository>([](ServiceContainer& s) {
        return std::make_shared<SqlitePromotionRepository>(s.Resolve<DatabaseManager>()); });
    c.RegisterSingleton<ISupportRepository>([](ServiceContainer& s) {
        return std::make_shared<SqliteSupportRepository>(s.Resolve<DatabaseManager>()); });

    c.RegisterSingleton<AuthenticationService>([](ServiceContainer& s) {
        return std::make_shared<AuthenticationService>(
            s.Resolve<DatabaseManager>(), s.Resolve<IUserRepository>(), s.Resolve<ICustomerRepository>(),
            s.Resolve<UserSession>(), s.Resolve<IClock>()); });

    c.RegisterSingleton<CustomerService>([](ServiceContainer& s) {
        return std::make_shared<CustomerService>(
            s.Resolve<DatabaseManager>(), s.Resolve<ICustomerRepository>(), s.Resolve<IUserRepository>(),
            s.Resolve<UserSession>(), s.Resolve<IClock>()); });

    c.RegisterSingleton<FlightService>([](ServiceContainer& s) {
        return std::make_shared<FlightService>(
            s.Resolve<DatabaseManager>(), s.Resolve<IAirportRepository>(), s.Resolve<IAirlineRepository>(),
            s.Resolve<IAircraftTypeRepository>(), s.Resolve<IFlightRepository>(), s.Resolve<IReservationRepository>(),
            s.Resolve<IPricingPolicy>(), s.Resolve<IClock>()); });

    c.RegisterSingleton<BookingService>([](ServiceContainer& s) {
        return std::make_shared<BookingService>(
            s.Resolve<DatabaseManager>(), s.Resolve<FlightService>(), s.Resolve<CustomerService>(),
            s.Resolve<IFlightRepository>(), s.Resolve<IReservationRepository>(), s.Resolve<ICustomerRepository>(),
            s.Resolve<IUserRepository>(), s.Resolve<IPaymentRepository>(), s.Resolve<IPricingPolicy>(),
            s.Resolve<UserSession>(), s.Resolve<IClock>()); });

    c.RegisterSingleton<PaymentService>([](ServiceContainer& s) {
        return std::make_shared<PaymentService>(
            s.Resolve<DatabaseManager>(), s.Resolve<BookingService>(), s.Resolve<IReservationRepository>(),
            s.Resolve<IPaymentRepository>(), s.Resolve<UserSession>(), s.Resolve<IClock>()); });

    c.RegisterSingleton<FlightManagementService>([](ServiceContainer& s) {
        return std::make_shared<FlightManagementService>(
            s.Resolve<DatabaseManager>(), s.Resolve<IAirportRepository>(), s.Resolve<IAirlineRepository>(),
            s.Resolve<IAircraftTypeRepository>(), s.Resolve<IFlightRepository>(), s.Resolve<IReservationRepository>(),
            s.Resolve<BookingService>(), s.Resolve<UserSession>(), s.Resolve<IClock>()); });

    c.RegisterSingleton<PromotionService>([](ServiceContainer& s) {
        return std::make_shared<PromotionService>(
            s.Resolve<DatabaseManager>(), s.Resolve<IPromotionRepository>(), s.Resolve<UserSession>(),
            s.Resolve<IClock>()); });

    c.RegisterSingleton<SupportService>([](ServiceContainer& s) {
        return std::make_shared<SupportService>(
            s.Resolve<DatabaseManager>(), s.Resolve<ISupportRepository>(), s.Resolve<IUserRepository>(),
            s.Resolve<IReservationRepository>(), s.Resolve<BookingService>(), s.Resolve<UserSession>(),
            s.Resolve<IClock>()); });
}

#pragma once

#include "../../Data/DatabaseManager.h"
#include "../IAirportRepository.h"
#include "../ICustomerRepository.h"
#include "../IFlightRepository.h"
#include "../IPaymentRepository.h"
#include "../IPromotionRepository.h"
#include "../IReservationRepository.h"
#include "../ISupportRepository.h"
#include "../IUserRepository.h"

#include <memory>

class SqliteAirportRepository : public IAirportRepository
{
public:
    explicit SqliteAirportRepository(std::shared_ptr<DatabaseManager> db) : m_db(std::move(db)) {}

    std::vector<Airport>   GetAll() override;
    std::optional<Airport> FindByCode(const std::string& code) override;
    std::vector<Airport>   Search(const std::string& keyword, int limit) override;
    std::vector<Airport>   FindByCodes(const std::vector<std::string>& codes) override;
    void Add(const Airport& airport) override;
    bool Update(const Airport& airport) override;
    bool Remove(const std::string& code) override;
    bool IsInUse(const std::string& code) override;

private:
    std::shared_ptr<DatabaseManager> m_db;
};

class SqliteAirlineRepository : public IAirlineRepository
{
public:
    explicit SqliteAirlineRepository(std::shared_ptr<DatabaseManager> db) : m_db(std::move(db)) {}

    std::vector<Airline>   GetAll() override;
    std::optional<Airline> FindByCode(const std::string& code) override;
    void Add(const Airline& airline) override;
    bool Update(const Airline& airline) override;
    bool Remove(const std::string& code) override;
    bool IsInUse(const std::string& code) override;

private:
    std::shared_ptr<DatabaseManager> m_db;
};

class SqliteAircraftTypeRepository : public IAircraftTypeRepository
{
public:
    explicit SqliteAircraftTypeRepository(std::shared_ptr<DatabaseManager> db) : m_db(std::move(db)) {}

    std::vector<AircraftType>   GetAll() override;
    std::optional<AircraftType> FindByCode(const std::string& code) override;
    void Add(const AircraftType& type) override;
    bool Update(const AircraftType& type) override;
    bool Remove(const std::string& code) override;
    bool IsInUse(const std::string& code) override;

private:
    std::vector<CabinSection> LoadCabins(const std::string& code);
    void InsertCabins(const AircraftType& type);

    std::shared_ptr<DatabaseManager> m_db;
};

class SqliteFlightRepository : public IFlightRepository
{
public:
    explicit SqliteFlightRepository(std::shared_ptr<DatabaseManager> db) : m_db(std::move(db)) {}

    int64_t               Add(const Flight& flight) override;
    bool                  Update(const Flight& flight) override;
    bool                  Remove(int64_t id) override;
    std::optional<Flight> FindById(int64_t id) override;
    std::vector<Flight>   FindAll(bool activeOnly) override;
    std::vector<Flight>   FindByFlightNumber(const std::string& flightNumber) override;
    std::vector<Flight>   FindByRoute(const std::string& from, const std::string& to,
                                      const std::optional<std::string>& airline) override;
    std::vector<Flight>   FindDepartingFrom(const std::string& from) override;
    std::vector<std::string> FindDestinationCodes(const std::string& from, int32_t onOrAfter) override;

    std::optional<FlightInstance> FindInstance(int64_t flightId, int32_t date) override;
    std::optional<FlightInstance> FindInstanceById(int64_t instanceId) override;
    FlightInstance                GetOrCreateInstance(int64_t flightId, int32_t date) override;
    void                          SetInstanceStatus(int64_t instanceId, FlightInstanceStatus status) override;
    std::vector<FlightInstance>   FindInstances(int64_t flightId, int32_t fromDate) override;
    bool                          HasInstances(int64_t flightId) override;

private:
    std::shared_ptr<DatabaseManager> m_db;
};

class SqliteReservationRepository : public IReservationRepository
{
public:
    explicit SqliteReservationRepository(std::shared_ptr<DatabaseManager> db) : m_db(std::move(db)) {}

    int64_t                AddBooking(const Booking& booking) override;
    std::optional<Booking> FindBookingById(int64_t id) override;
    std::optional<Booking> FindBookingByCode(const std::string& code) override;
    bool                   ConfirmationCodeExists(const std::string& code) override;
    void                   UpdateBookingStatus(int64_t id, BookingStatus status) override;
    std::vector<Booking>   FindBookingsForUser(int64_t userId, int64_t selfCustomerId) override;
    std::vector<Booking>   FindBookingsForCustomer(int64_t customerId) override;
    std::vector<Booking>   FindBookingsByPassengerName(const std::string& keyword, int limit) override;
    std::vector<Booking>   FindRecentBookings(int limit) override;

    int64_t                    AddReservation(const Reservation& r) override;
    std::optional<Reservation> FindReservationById(int64_t id) override;
    std::vector<Reservation>   FindReservationsByBooking(int64_t bookingId) override;
    std::vector<Reservation>   FindActiveReservationsByInstance(int64_t instanceId) override;
    void                       UpdateReservation(const Reservation& r) override;

    std::vector<int>     FindTakenSeats(int64_t instanceId) override;
    std::vector<int32_t> FindDatesWithActiveReservations(int64_t flightId, int32_t fromDate) override;
    std::vector<int64_t> ExpireStaleHolds(int64_t nowUnix) override;

private:
    std::shared_ptr<DatabaseManager> m_db;
};

class SqliteCustomerRepository : public ICustomerRepository
{
public:
    explicit SqliteCustomerRepository(std::shared_ptr<DatabaseManager> db) : m_db(std::move(db)) {}

    int64_t                 Add(const Customer& customer) override;
    bool                    Update(const Customer& customer) override;
    bool                    Remove(int64_t id) override;
    std::optional<Customer> FindById(int64_t id) override;
    std::vector<Customer>   Search(const std::string& keyword, int limit) override;

    std::vector<Customer> FindSavedByUser(int64_t userId) override;
    void                  SaveForUser(int64_t userId, int64_t customerId) override;
    bool                  UnsaveForUser(int64_t userId, int64_t customerId) override;
    bool                  IsSavedByUser(int64_t userId, int64_t customerId) override;

    bool HasReservations(int64_t customerId) override;
    bool IsSelfOfAnyUser(int64_t customerId) override;

private:
    std::shared_ptr<DatabaseManager> m_db;
};

class SqliteUserRepository : public IUserRepository
{
public:
    explicit SqliteUserRepository(std::shared_ptr<DatabaseManager> db) : m_db(std::move(db)) {}

    int64_t             Add(const User& user) override;
    std::optional<User> FindById(int64_t id) override;
    std::optional<User> FindByUsername(const std::string& username) override;
    bool                UsernameExists(const std::string& username) override;
    std::vector<User>   GetAll() override;
    int                 CountActiveByRole(UserRole role) override;

    void UpdatePassword(int64_t id, const std::string& hash, const std::string& salt) override;
    void UpdateRole(int64_t id, UserRole role) override;
    void SetActive(int64_t id, bool active) override;

private:
    std::shared_ptr<DatabaseManager> m_db;
};

class SqlitePaymentRepository : public IPaymentRepository
{
public:
    explicit SqlitePaymentRepository(std::shared_ptr<DatabaseManager> db) : m_db(std::move(db)) {}

    int64_t              Add(const Payment& payment) override;
    std::vector<Payment> FindByBooking(int64_t bookingId) override;

private:
    std::shared_ptr<DatabaseManager> m_db;
};

class SqlitePromotionRepository : public IPromotionRepository
{
public:
    explicit SqlitePromotionRepository(std::shared_ptr<DatabaseManager> db) : m_db(std::move(db)) {}

    std::vector<Promotion>   GetAll(bool activeOnly) override;
    std::optional<Promotion> FindById(int64_t id) override;
    int64_t                  Add(const Promotion& p) override;
    bool                     Update(const Promotion& p) override;
    bool                     Remove(int64_t id) override;

    std::optional<PromotionLogEntry> FindLog(int yearMonth) override;
    void                             SaveLog(const PromotionLogEntry& entry) override;

private:
    std::shared_ptr<DatabaseManager> m_db;
};

class SqliteSupportRepository : public ISupportRepository
{
public:
    explicit SqliteSupportRepository(std::shared_ptr<DatabaseManager> db) : m_db(std::move(db)) {}

    int64_t                       Add(const SupportMessage& message) override;
    std::optional<SupportMessage> FindById(int64_t id) override;
    std::vector<SupportMessage>   FindByUser(int64_t userId) override;
    std::vector<SupportMessage>   FindAll(bool openOnly) override;
    bool                          HasOpenForBooking(int64_t bookingId) override;
    void                          SaveReply(int64_t id, const std::string& reply, int64_t repliedBy,
                                            int64_t repliedAt) override;

private:
    std::shared_ptr<DatabaseManager> m_db;
};

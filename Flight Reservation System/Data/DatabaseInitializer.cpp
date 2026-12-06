#include "pch.h"
#include "DatabaseInitializer.h"
#include "Schema.h"
#include "../Common/PasswordHasher.h"
#include "../Repositories/Sqlite/SqliteRepositories.h"

#include <string>

int DatabaseInitializer::CurrentVersion(DatabaseManager& db)
{
    auto st = db.Prepare("PRAGMA user_version");
    st.Step();
    return static_cast<int>(st.GetInt(0));
}

void DatabaseInitializer::Initialize(DatabaseManager& db, const IClock& clock, bool seedSampleData)
{
    DatabaseManager::Transaction tx(db);
    int version = CurrentVersion(db);
    if (version > kSchemaVersion)
        throw SqliteError("The database was created by a newer version of this application.");
    if (version == kSchemaVersion)
    {
        tx.Commit();
        return;
    }

    if (version == 0)
    {
        db.Exec(kSchemaSql);
        if (seedSampleData) SeedSampleData(db, clock);
    }
    else
    {
        if (version < 2) db.Exec(kMigrationV2Sql);
    }
    db.Exec(("PRAGMA user_version = " + std::to_string(kSchemaVersion) + ";").c_str());
    tx.Commit();
}

namespace
{
    CabinSection Cabin(SeatClass c, int first, int last, const char* layout)
    {
        CabinSection s;
        s.seatClass = c;
        s.firstRow = first;
        s.lastRow = last;
        s.seatLayout = layout;
        return s;
    }

    Flight MakeFlight(const char* number, const char* airline, const char* from, const char* to,
                      int hh, int mm, int duration, uint8_t days, const char* aircraft, int64_t fareCents)
    {
        Flight f;
        f.flightNumber = number;
        f.airlineCode = airline;
        f.fromAirport = from;
        f.toAirport = to;
        f.departureMinutes = hh * 60 + mm;
        f.durationMinutes = duration;
        f.daysOfWeek = days;
        f.aircraftType = aircraft;
        f.baseFareCents = fareCents;
        f.validFrom = DateUtil::Make(2026, 1, 1);
        f.isActive = true;
        return f;
    }
}

void DatabaseInitializer::SeedSampleData(DatabaseManager& dbRef, const IClock& clock)
{
    std::shared_ptr<DatabaseManager> db(std::shared_ptr<DatabaseManager>(), &dbRef);
    SqliteAirportRepository airports(db);
    SqliteAirlineRepository airlines(db);
    SqliteAircraftTypeRepository aircraft(db);
    SqliteFlightRepository flights(db);
    SqliteCustomerRepository customers(db);
    SqliteUserRepository users(db);
    SqlitePromotionRepository promotions(db);

    const Airport kAirports[] = {
        { "YYC", "Calgary International Airport", "Calgary", "Canada", -420 },
        { "YEG", "Edmonton International Airport", "Edmonton", "Canada", -420 },
        { "YVR", "Vancouver International Airport", "Vancouver", "Canada", -480 },
        { "YYJ", "Victoria International Airport", "Victoria", "Canada", -480 },
        { "YWG", "Winnipeg James Armstrong Richardson International Airport", "Winnipeg", "Canada", -360 },
        { "YYZ", "Toronto Pearson International Airport", "Toronto", "Canada", -300 },
        { "YTZ", "Billy Bishop Toronto City Airport", "Toronto", "Canada", -300 },
        { "YOW", "Ottawa Macdonald-Cartier International Airport", "Ottawa", "Canada", -300 },
        { "YUL", "Montreal-Trudeau International Airport", "Montreal", "Canada", -300 },
        { "YHZ", "Halifax Stanfield International Airport", "Halifax", "Canada", -240 },
        { "LAX", "Los Angeles International Airport", "Los Angeles", "United States", -480 },
        { "JFK", "John F. Kennedy International Airport", "New York", "United States", -300 },
        { "LHR", "Heathrow Airport", "London", "United Kingdom", 0 },
    };
    for (const auto& a : kAirports) airports.Add(a);

    const Airline kAirlines[] = {
        { "WS", "WestJet" },
        { "AC", "Air Canada" },
        { "PD", "Porter Airlines" },
        { "F8", "Flair Airlines" },
    };
    for (const auto& a : kAirlines) airlines.Add(a);

    AircraftType b738{ "B738", "Boeing 737-800", {
        Cabin(SeatClass::Business, 1, 3, "AC-DF"),
        Cabin(SeatClass::Economy, 4, 30, "ABC-DEF") } };
    AircraftType a320{ "A320", "Airbus A320", {
        Cabin(SeatClass::Business, 1, 3, "AC-DF"),
        Cabin(SeatClass::Economy, 4, 26, "ABC-DEF") } };
    AircraftType b789{ "B789", "Boeing 787-9 Dreamliner", {
        Cabin(SeatClass::Business, 1, 8, "A-DG-K"),
        Cabin(SeatClass::PremiumEconomy, 21, 24, "AC-DEF-HK"),
        Cabin(SeatClass::Economy, 25, 50, "ABC-DEF-GHK") } };
    AircraftType dh8d{ "DH8D", "De Havilland Dash 8-400", {
        Cabin(SeatClass::Economy, 1, 20, "AC-DF") } };
    AircraftType e195{ "E295", "Embraer E195-E2", {
        Cabin(SeatClass::Business, 1, 3, "AC-DF"),
        Cabin(SeatClass::Economy, 4, 30, "AC-DF") } };
    for (const auto* t : { &b738, &a320, &b789, &dh8d, &e195 }) aircraft.Add(*t);

    using namespace DaysOfWeek;
    const Flight kFlights[] = {
        MakeFlight("WS001",  "WS", "YYZ", "YVR", 12,  0, 300, Weekdays, "B738", 25900),
        MakeFlight("WS002",  "WS", "YVR", "YYZ",  8,  0, 270, Weekdays, "B738", 25900),
        MakeFlight("WS101",  "WS", "YYC", "YVR",  7,  0,  90, Daily,    "B738", 14900),
        MakeFlight("WS103",  "WS", "YYC", "YVR", 17, 30,  90, Daily,    "B738", 16900),
        MakeFlight("WS102",  "WS", "YVR", "YYC",  9, 30,  85, Daily,    "B738", 14900),
        MakeFlight("AC209",  "AC", "YYC", "YVR", 10, 15,  95, Daily,    "A320", 15900),
        MakeFlight("AC134",  "AC", "YYC", "YYZ",  8,  0, 240, Daily,    "A320", 29900),
        MakeFlight("WS660",  "WS", "YYC", "YYZ", 13,  0, 235, Mon | Wed | Fri, "B738", 27900),
        MakeFlight("AC135",  "AC", "YYZ", "YYC", 18,  0, 265, Daily,    "A320", 29900),
        MakeFlight("PD236",  "PD", "YTZ", "YUL",  7, 30,  70, Weekdays, "DH8D", 12900),
        MakeFlight("PD239",  "PD", "YUL", "YTZ", 17, 45,  75, Weekdays, "DH8D", 12900),
        MakeFlight("AC401",  "AC", "YYZ", "YUL",  7,  0,  75, Weekdays, "A320", 13900),
        MakeFlight("WS3105", "WS", "YEG", "YYC",  6, 45,  55, Daily,    "DH8D",  9900),
        MakeFlight("WS3106", "WS", "YYC", "YEG", 20, 15,  55, Daily,    "DH8D",  9900),
        MakeFlight("PD551",  "PD", "YYC", "YTZ", 11, 20, 230, Tue | Thu | Sat, "E295", 21900),
        MakeFlight("F8501",  "F8", "YEG", "YYZ", 14, 10, 230, Tue | Sat, "B738", 15900),
        MakeFlight("AC1150", "AC", "YYC", "YWG",  9,  5, 110, Weekdays, "A320", 18900),
        MakeFlight("WS1510", "WS", "YYC", "LAX", 10, 40, 180, Weekend,  "B738", 32900),
        MakeFlight("AC851",  "AC", "YYC", "LHR", 19,  0, 540, Tue | Thu | Sat, "B789", 89900),
        MakeFlight("AC850",  "AC", "LHR", "YYC", 13, 15, 570, Wed | Fri | Sun, "B789", 89900),
        MakeFlight("AC760",  "AC", "YYZ", "JFK",  9, 30,  95, Daily,    "A320", 21900),
        MakeFlight("WS204",  "WS", "YVR", "YYJ", 15,  0,  35, Daily,    "DH8D",  8900),
        MakeFlight("AC608",  "AC", "YUL", "YHZ", 16, 20, 100, Weekdays, "A320", 17900),
    };
    for (const auto& f : kFlights) flights.Add(f);

    struct SeedUser { const char* username; const char* password; UserRole role;
                      const char* first; const char* last; const char* email; const char* phone; };
    const SeedUser kUsers[] = {
        { "admin", "admin123", UserRole::Admin,    "System", "Administrator", "admin@frs.local", "" },
        { "agent", "agent123", UserRole::Agent,    "Frank",  "Agent",         "agent@frs.local", "403-555-0100" },
        { "alice", "alice123", UserRole::Customer, "Alice",  "Smith",         "alice@example.com", "403-555-0123" },
    };
    int64_t now = clock.NowUnix();
    for (const auto& su : kUsers)
    {
        Customer c;
        c.firstName = su.first;
        c.lastName = su.last;
        c.email = su.email;
        c.phoneNumber = su.phone;
        c.createdAt = now;
        int64_t customerId = customers.Add(c);

        auto hashed = PasswordHasher::Hash(su.password);
        User u;
        u.username = su.username;
        u.passwordHash = hashed.hash;
        u.salt = hashed.salt;
        u.role = su.role;
        u.selfCustomerId = customerId;
        u.createdAt = now;
        int64_t userId = users.Add(u);

        if (std::string(su.username) == "alice")
        {
            Customer bob;
            bob.firstName = "Bob";
            bob.lastName = "Smith";
            bob.createdAt = now;
            customers.SaveForUser(userId, customers.Add(bob));
        }
    }

    const Promotion kPromotions[] = {
        { 0, "Winter Escape Sale", "Save 15% on flights to Los Angeles booked this month.", 15, true },
        { 0, "Weekend Getaway", "Fly to Vancouver or Victoria this weekend and save 10%.", 10, true },
        { 0, "Business Class Upgrade Week", "Business class fares are 20% off on Air Canada transcontinental flights.", 20, true },
        { 0, "Family Travel Deal", "Kids fly for 25% less when travelling with an adult.", 25, true },
        { 0, "London Calling", "Return fares to London from $899 — limited seats.", 0, true },
    };
    for (const auto& p : kPromotions) promotions.Add(p);
}

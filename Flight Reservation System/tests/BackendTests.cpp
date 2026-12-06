#include "pch.h"
#include "../Common/AppHost.h"
#include "../Data/DatabaseInitializer.h"
#include "../Services/Headers/AuthenticationService.h"
#include "../Services/Headers/BookingService.h"
#include "../Services/Headers/CustomerService.h"
#include "../Services/Headers/FlightManagementService.h"
#include "../Services/Headers/FlightService.h"
#include "../Services/Headers/PaymentService.h"
#include "../Services/Headers/PromotionService.h"
#include "../Services/Headers/SeatLayoutService.h"
#include "../Services/Headers/SupportService.h"
#include "../Data/Schema.h"

#include <algorithm>
#include <cstdio>
#include <functional>
#include <set>
#include <thread>

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond)                                                                    \
    do {                                                                               \
        ++g_checks;                                                                    \
        if (!(cond)) { ++g_failures; std::printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

template <typename TErr>
static bool Throws(const std::function<void()>& fn)
{
    try { fn(); }
    catch (const TErr&) { return true; }
    catch (const std::exception& e) { std::printf("    (unexpected exception: %s)\n", e.what()); return false; }
    return false;
}

static bool HasCode(const std::vector<Airport>& list, const std::string& code)
{
    return std::any_of(list.begin(), list.end(), [&](const Airport& a) { return a.code == code; });
}

static const FlightOffer* FindOffer(const std::vector<FlightOffer>& offers, const std::string& number)
{
    for (const auto& o : offers)
        if (o.flightNumber == number) return &o;
    return nullptr;
}

static int64_t FlightIdOf(FlightService& fs, const std::string& number)
{
    for (const auto& s : fs.GetSchedules())
        if (s.flight.flightNumber == number) return s.flight.id;
    return 0;
}

static PaymentRequest Card(const std::string& number)
{
    PaymentRequest p;
    p.cardHolder = "Alice Smith";
    p.cardNumber = number;
    p.expiryMonth = 12;
    p.expiryYear = 2029;
    p.cvv = "123";
    return p;
}

int main()
{
    auto clock = std::make_shared<FixedClock>(20261204, 20 * 60, 1'800'000'000);
    AppHost::Initialize(":memory:", clock);

    auto auth = AppHost::Get<AuthenticationService>();
    auto flights = AppHost::Get<FlightService>();
    auto customers = AppHost::Get<CustomerService>();
    auto bookings = AppHost::Get<BookingService>();
    auto payments = AppHost::Get<PaymentService>();
    auto admin = AppHost::Get<FlightManagementService>();
    auto promos = AppHost::Get<PromotionService>();
    auto session = AppHost::Get<UserSession>();

    std::puts("[dates]");
    CHECK(DateUtil::DayOfWeek(20261204) == 4);
    CHECK(DateUtil::AddDays(20261231, 1) == 20270101);
    CHECK(DateUtil::AddDays(20280228, 1) == 20280229);
    CHECK(DateUtil::Parse("2026-12-07").value_or(0) == 20261207);
    CHECK(!DateUtil::Parse("2026-02-30"));
    CHECK(TimeUtil::Parse("7:05").value_or(-1) == 425);
    CHECK(FormatMoney(14900) == "$149.00" && FormatMoney(5) == "$0.05");

    std::puts("[airports & destinations]");
    auto toronto = flights->SearchAirports("toronto");
    CHECK(toronto.size() == 2 && HasCode(toronto, "YYZ") && HasCode(toronto, "YTZ"));
    CHECK(flights->SearchAirports("yyc").front().code == "YYC");
    auto dest = flights->GetReachableDestinations("yyc");
    CHECK(HasCode(dest, "YVR") && HasCode(dest, "YYZ") && HasCode(dest, "YTZ") && HasCode(dest, "LHR"));
    CHECK(!HasCode(dest, "YYC") && !HasCode(dest, "YUL"));
    CHECK(flights->GetReachableDestinations("XXX").empty());

    std::puts("[search]");
    FlightSearchCriteria c;
    c.fromAirport = "YYZ"; c.toAirport = "YVR"; c.date = 20261207; c.passengers = 2;
    auto r1 = flights->SearchFlights(c);
    CHECK(r1.size() == 1 && r1[0].flightNumber == "WS001" && r1[0].departureMinutes == 720);
    CHECK(r1.size() == 1 && r1[0].arrivalMinutes == 720 + 300 - 180);
    c.date = 20261205;
    CHECK(flights->SearchFlights(c).empty());

    c.fromAirport = "YYC"; c.toAirport = "YVR"; c.date = 20261204;
    CHECK(flights->SearchFlights(c).empty());
    c.date = 20261205;
    auto r2 = flights->SearchFlights(c);
    CHECK(r2.size() == 3);
    c.airlineCode = "ac";
    CHECK(flights->SearchFlights(c).size() == 1);
    c.airlineCode.reset();
    c.earliestDeparture = 9 * 60; c.latestDeparture = 12 * 60;
    auto r3 = flights->SearchFlights(c);
    CHECK(r3.size() == 1 && r3[0].flightNumber == "AC209");
    c.earliestDeparture.reset(); c.latestDeparture.reset();
    c.seatClass = SeatClass::First;
    CHECK(flights->SearchFlights(c).empty());
    c.seatClass.reset();

    CHECK(Throws<ValidationError>([&] { auto x = c; x.passengers = 0; flights->SearchFlights(x); }));
    CHECK(Throws<ValidationError>([&] { auto x = c; x.passengers = 6; flights->SearchFlights(x); }));
    CHECK(Throws<ValidationError>([&] { auto x = c; x.date = 20261201; flights->SearchFlights(x); }));
    CHECK(Throws<ValidationError>([&] { auto x = c; x.toAirport = "YYC"; flights->SearchFlights(x); }));

    FlightSearchCriteria lhr;
    lhr.fromAirport = "YYC"; lhr.toAirport = "LHR"; lhr.date = 20261205; lhr.passengers = 1;
    auto r4 = flights->SearchFlights(lhr);
    CHECK(r4.size() == 1 && r4[0].arrivalDate == 20261206 && r4[0].arrivalMinutes == 11 * 60);
    CHECK(r4.size() == 1 && r4[0].cabins.size() == 3);

    std::puts("[seat layout]");
    auto ws101 = *FindOffer(r2, "WS101");
    auto map = flights->GetSeatMap(ws101.flightId, 20261205);
    CHECK(map.totalSeats == 12 + 27 * 6 && map.availableSeats == map.totalSeats);
    CHECK(map.rows.size() == 30 && map.rows[0].seats.size() == 4 && map.rows[3].seats[0].label == "4A");
    auto b738 = admin->GetAircraftTypes();
    auto it738 = std::find_if(b738.begin(), b738.end(), [](const AircraftType& t) { return t.code == "B738"; });
    CHECK(it738 != b738.end());
    int seat12A = SeatLayoutService::IndexOf(*it738, "12a").value_or(-1);
    CHECK(seat12A == 12 + 8 * 6);
    CHECK(SeatLayoutService::Label(*it738, seat12A) == "12A");
    {
        AircraftType bad{ "BAD", "Bad", { CabinSection{ SeatClass::Economy, 1, 5, "ABC-DEF" },
                                          CabinSection{ SeatClass::Business, 5, 6, "AC" } } };
        CHECK(Throws<ValidationError>([&] { SeatLayoutService::Validate(bad); }));
        AircraftType big{ "BIG", "Too big", { CabinSection{ SeatClass::Economy, 1, 99, "ABC-DEFG-HJK" } } };
        CHECK(Throws<ValidationError>([&] { SeatLayoutService::Validate(big); }));
    }

    std::puts("[auth]");
    BookingRequest req;
    req.flightId = ws101.flightId; req.date = 20261205; req.seatClass = SeatClass::Economy;
    CHECK(Throws<UnauthorizedError>([&] { bookings->CreateBooking(req); }));
    CHECK(Throws<UnauthorizedError>([&] { auth->Login("alice", "wrong"); }));
    auto alice = auth->Login("ALICE", "alice123");
    CHECK(alice.role == UserRole::Customer && session->IsSignedIn());

    std::puts("[booking + payment]");
    auto passengers = customers->GetBookablePassengers();
    CHECK(passengers.size() == 2 && passengers[0].id == alice.selfCustomerId);
    int64_t bobId = passengers[1].id;
    req.passengers = { { alice.selfCustomerId, seat12A }, { bobId, std::nullopt } };
    auto b1 = bookings->CreateBooking(req);
    CHECK(b1.booking.status == BookingStatus::PendingPayment);
    CHECK(b1.reservations.size() == 2 && b1.reservations[0].seatLabel == "12A");
    CHECK(b1.totalCents == 2 * 14900 && b1.balanceDueCents == 2 * 14900 && b1.canPay);
    CHECK(flights->GetSeatMap(ws101.flightId, 20261205).availableSeats == map.totalSeats - 2);
    CHECK(flights->GetSeatMap(ws101.flightId, 20261205).occupancy[seat12A]);

    CHECK(Throws<ValidationError>([&] { payments->PayBooking(b1.booking.id, Card("4111111111111112")); }));
    CHECK(Throws<PaymentDeclinedError>([&] { payments->PayBooking(b1.booking.id, Card("4000000000000002")); }));
    CHECK(bookings->GetBooking(b1.booking.id).booking.status == BookingStatus::PendingPayment);
    auto paid = payments->PayBooking(b1.booking.id, Card("4111 1111 1111 1111"));
    CHECK(paid.booking.status == BookingStatus::Confirmed && paid.balanceDueCents == 0);
    CHECK(paid.paidCents == 2 * 14900 && paid.payments.size() == 2);
    CHECK(paid.payments.back().cardLast4 == "1111");
    CHECK(Throws<ConflictError>([&] { payments->PayBooking(b1.booking.id, Card("4111111111111111")); }));
    CHECK(bookings->GetBookingByCode(b1.booking.confirmationCode).booking.id == b1.booking.id);

    std::puts("[conflicts]");
    CHECK(Throws<ConflictError>([&] { bookings->CreateBooking(req); }));
    {
        auto newbie = auth->Register({ "carol", "carol123", "Carol", "Jones", "carol@example.com", "", std::nullopt });
        CHECK(Throws<ConflictError>([&] {
            auth->Register({ "Carol", "whatever", "C", "J", "c@example.com", "", std::nullopt }); }));
        CHECK(Throws<ValidationError>([&] {
            auth->Register({ "noemail", "whatever", "N", "E", "", "", std::nullopt }); }));
        BookingRequest steal = req;
        steal.passengers = { { newbie.selfCustomerId, seat12A } };
        CHECK(Throws<ConflictError>([&] { bookings->CreateBooking(steal); }));
        steal.passengers = { { bobId, std::nullopt } };
        CHECK(Throws<ForbiddenError>([&] { bookings->CreateBooking(steal); }));
        CHECK(Throws<ForbiddenError>([&] { bookings->GetBooking(b1.booking.id); }));
        steal.passengers = { { newbie.selfCustomerId, std::nullopt } };
        steal.seatClass = SeatClass::First;
        CHECK(Throws<ValidationError>([&] { bookings->CreateBooking(steal); }));

        std::puts("[hold expiry]");
        steal.seatClass = SeatClass::Business;
        auto held = bookings->CreateBooking(steal);
        int before = flights->GetSeatMap(ws101.flightId, 20261205).availableSeats;
        clock->AdvanceSeconds(16 * 60);
        CHECK(flights->GetSeatMap(ws101.flightId, 20261205).availableSeats == before + 1);
        CHECK(Throws<ConflictError>([&] { payments->PayBooking(held.booking.id, Card("4111111111111111")); }));
        CHECK(bookings->GetBooking(held.booking.id).booking.status == BookingStatus::Expired);
        auth->Logout();
    }

    std::puts("[modify]");
    auth->Login("alice", "alice123");
    auto bobRes = b1.reservations[1].reservation;
    int seat12C = SeatLayoutService::IndexOf(*it738, "12C").value_or(-1);
    auto moved = bookings->ChangeSeat(bobRes.id, seat12C);
    CHECK(moved.reservations[1].seatLabel == "12C");
    CHECK(Throws<ConflictError>([&] { bookings->ChangeSeat(bobRes.id, seat12A); }));
    CHECK(Throws<ValidationError>([&] { bookings->ChangeSeat(bobRes.id, 0); }));

    int64_t ws103 = FlightIdOf(*flights, "WS103");
    auto changed = bookings->ChangeFlight(b1.booking.id, ws103, 20261205);
    CHECK(changed.flight.flightNumber == "WS103" && changed.totalCents == 2 * 16900);
    CHECK(changed.paidCents == 2 * 16900);
    CHECK(flights->GetSeatMap(ws101.flightId, 20261205).availableSeats == map.totalSeats);
    CHECK(Throws<ValidationError>([&] { bookings->ChangeFlight(b1.booking.id, FlightIdOf(*flights, "AC134"), 20261205); }));

    auto partial = bookings->CancelReservation(changed.reservations[1].reservation.id);
    CHECK(partial.booking.status == BookingStatus::Confirmed && partial.totalCents == 16900);
    CHECK(partial.paidCents == 16900);
    auto cancelled = bookings->CancelBooking(b1.booking.id);
    CHECK(cancelled.booking.status == BookingStatus::Cancelled && cancelled.paidCents == 0);
    CHECK(Throws<ConflictError>([&] { bookings->CancelBooking(b1.booking.id); }));
    auto history = bookings->GetMyBookings();
    CHECK(history.size() == 1 && history[0].status == BookingStatus::Cancelled && history[0].passengerCount == 2);

    std::puts("[customers]");
    Customer dave; dave.firstName = "Dave"; dave.lastName = "Smith"; dave.email = "not-an-email";
    CHECK(Throws<ValidationError>([&] { customers->AddSavedPassenger(dave); }));
    dave.email = "dave@example.com";
    auto daveSaved = customers->AddSavedPassenger(dave);
    CHECK(customers->GetSavedPassengers().size() == 2);
    customers->RemoveSavedPassenger(daveSaved.id);
    CHECK(customers->GetSavedPassengers().size() == 1);
    CHECK(Throws<ForbiddenError>([&] { customers->SearchCustomers("smith"); }));
    CHECK(Throws<ForbiddenError>([&] { admin->RemoveFlight(ws103); }));

    std::puts("[one-off & frequent passengers]");
    {
        Customer guest; guest.firstName = "Gina"; guest.lastName = "Guest";
        auto g = customers->AddPassenger(guest, false);
        CHECK(customers->CanActFor(g.id));
        CHECK(customers->GetSavedPassengers().size() == 1);
        BookingRequest gr;
        gr.flightId = FlightIdOf(*flights, "AC209"); gr.date = 20261207; gr.seatClass = SeatClass::Economy;
        gr.passengers = { { g.id, std::nullopt } };
        auto gb = bookings->CreateBooking(gr);
        CHECK(gb.reservations.size() == 1 && gb.reservations[0].passenger.firstName == "Gina");
        bookings->CancelBooking(gb.booking.id);
        for (int i = 0; i < 3; ++i)
        {
            Customer f; f.firstName = "Fam"; f.lastName = std::to_string(i);
            customers->AddSavedPassenger(f);
        }
        CHECK(customers->GetBookablePassengers().size() == 5);
        CHECK(!customers->CanSaveMorePassengers());
        Customer extra; extra.firstName = "Too"; extra.lastName = "Many";
        CHECK(Throws<ConflictError>([&] { customers->AddPassenger(extra, true); }));
        CHECK(customers->AddPassenger(extra, false).id > 0);
        auto saved = customers->GetSavedPassengers();
        for (const auto& p : saved)
            if (p.firstName == "Fam") customers->RemoveSavedPassenger(p.id);
        CHECK(customers->CanSaveMorePassengers());
    }

    std::puts("[support]");
    auto support = AppHost::Get<SupportService>();
    {
        CHECK(Throws<ValidationError>([&] { support->SubmitMessage("   "); }));
        auto m = support->SubmitMessage("Can I bring my cat?");
        CHECK(m.status == SupportStatus::Open && m.username == "alice");
        CHECK(Throws<ConflictError>([&] { support->RequestBookingChange(b1.booking.id); }));
        CHECK(support->GetMyMessages().size() == 1);
        CHECK(Throws<ForbiddenError>([&] { support->GetMessages(true); }));
    }

    std::puts("[agent]");
    auth->Login("agent", "agent123");
    CHECK(customers->SearchCustomers("smith").size() >= 2);
    CHECK(!bookings->SearchBookings("smith").empty());
    BookingRequest agentReq;
    agentReq.flightId = ws103; agentReq.date = 20261205; agentReq.seatClass = SeatClass::Economy;
    agentReq.passengers = { { bobId, std::nullopt } };
    auto agentBooking = bookings->CreateBooking(agentReq);
    payments->PayBooking(agentBooking.booking.id, Card("5555555555554444"));
    auto manifest = bookings->GetPassengerManifest(ws103, 20261205);
    CHECK(manifest.passengers.size() == 1 && manifest.passengers[0].passenger.firstName == "Bob");
    auto departures = flights->GetDepartures(20261205, std::string("YYC"));
    CHECK(!departures.empty());
    CHECK(Throws<ForbiddenError>([&] { admin->CancelFlightOnDate(ws103, 20261205); }));
    {
        auto open = support->GetMessages(true);
        CHECK(open.size() == 1);
        auto replied = support->Reply(open[0].id, "Yes, in a carrier.");
        CHECK(replied.status == SupportStatus::Answered && replied.repliedBy == "agent");
        CHECK(support->GetMessages(true).empty() && support->GetMessages(false).size() == 1);
    }

    std::puts("[alice: history and change request]");
    auth->Login("alice", "alice123");
    CHECK(bookings->GetMyBookings().size() == 2);
    CHECK(support->GetMyMessages()[0].reply == "Yes, in a carrier.");
    {
        BookingRequest cr;
        cr.flightId = FlightIdOf(*flights, "AC209"); cr.date = 20261208; cr.seatClass = SeatClass::Business;
        cr.passengers = { { alice.selfCustomerId, std::nullopt } };
        auto cb = bookings->CreateBooking(cr);
        auto req = support->RequestBookingChange(cb.booking.id, "Prefer the afternoon flight");
        CHECK(req.bookingCode == cb.booking.confirmationCode);
        CHECK(Throws<ConflictError>([&] { support->RequestBookingChange(cb.booking.id); }));
        bookings->CancelBooking(cb.booking.id);
    }

    std::puts("[admin]");
    auth->Login("admin", "admin123");
    Flight nf;
    nf.flightNumber = "WS777"; nf.airlineCode = "WS"; nf.fromAirport = "yyc"; nf.toAirport = "yow";
    nf.departureMinutes = 9 * 60; nf.durationMinutes = 230; nf.daysOfWeek = DaysOfWeek::Daily;
    nf.aircraftType = "B738"; nf.baseFareCents = 25000; nf.validFrom = 20261201;
    auto added = admin->AddFlight(nf);
    CHECK(added.id > 0 && added.fromAirport == "YYC");
    CHECK(HasCode(flights->GetReachableDestinations("YYC"), "YOW"));
    CHECK(Throws<ConflictError>([&] { admin->AddFlight(nf); }));
    auto badNumber = nf; badNumber.flightNumber = "AC777";
    CHECK(Throws<ValidationError>([&] { admin->AddFlight(badNumber); }));
    auto badAirport = nf; badAirport.flightNumber = "WS778"; badAirport.toAirport = "ZZZ";
    CHECK(Throws<ValidationError>([&] { admin->AddFlight(badAirport); }));

    auto ws103Flight = admin->GetFlight(ws103);
    auto retype = ws103Flight; retype.aircraftType = "A320";
    CHECK(Throws<ConflictError>([&] { admin->UpdateFlight(retype); }));
    auto retime = ws103Flight; retime.departureMinutes = 18 * 60;
    CHECK(admin->UpdateFlight(retime).departureMinutes == 18 * 60);
    auto noSat = ws103Flight; noSat.daysOfWeek = DaysOfWeek::Weekdays;
    CHECK(Throws<ConflictError>([&] { admin->UpdateFlight(noSat); }));
    CHECK(Throws<ConflictError>([&] { admin->RemoveFlight(ws103); }));

    int n = admin->CancelFlightOnDate(ws103, 20261205);
    CHECK(n == 1);
    auth->Login("agent", "agent123");
    auto refunded = bookings->GetBooking(agentBooking.booking.id);
    CHECK(refunded.booking.status == BookingStatus::Cancelled && refunded.paidCents == 0);
    CHECK(refunded.flight.isCancelled);
    c.date = 20261205;
    CHECK(!FindOffer(flights->SearchFlights(c), "WS103"));
    auth->Login("admin", "admin123");
    CHECK(admin->RemoveFlight(ws103) == FlightManagementService::RemoveResult::Deactivated);
    CHECK(admin->RemoveFlight(added.id) == FlightManagementService::RemoveResult::Deleted);
    CHECK(Throws<ConflictError>([&] { admin->RemoveAirport("YYC"); }));
    CHECK(Throws<ConflictError>([&] { auth->SetUserRole(auth->Login("admin", "admin123").id, UserRole::Agent); }));
    CHECK(auth->GetAllUsers().size() == 4);

    std::puts("[promotions]");
    auto p1 = promos->GetPromotionToShow();
    CHECK(p1.has_value());
    CHECK(!promos->GetPromotionToShow().has_value());
    CHECK(promos->GetCurrentPromotion().has_value() && promos->GetCurrentPromotion()->id == p1->id);
    clock->Set(20270101, 9 * 60);
    CHECK(promos->GetPromotionToShow().has_value());
    CHECK(!promos->GetPromotionToShow().has_value());
    clock->Set(20261204, 20 * 60);

    std::puts("[concurrency]");
    {
        auth->Login("agent", "agent123");
        int64_t ac209 = FlightIdOf(*flights, "AC209");
        std::vector<int64_t> pax;
        for (int i = 0; i < 16; ++i)
        {
            Customer p; p.firstName = "Pax"; p.lastName = std::to_string(i);
            pax.push_back(customers->CreateCustomer(p).id);
        }
        std::vector<std::thread> threads;
        std::vector<int> ok(16, 0);
        for (int i = 0; i < 16; ++i)
        {
            threads.emplace_back([&, i] {
                BookingRequest r; r.flightId = ac209; r.date = 20261206; r.seatClass = SeatClass::Economy;
                r.passengers = { { pax[i], std::nullopt } };
                try { bookings->CreateBooking(r); ok[i] = 1; } catch (...) {}
            });
        }
        for (auto& t : threads) t.join();
        CHECK(std::count(ok.begin(), ok.end(), 1) == 16);
        auto m2 = bookings->GetPassengerManifest(ac209, 20261206);
        std::set<std::string> labels;
        for (const auto& e : m2.passengers) labels.insert(e.seatLabel);
        CHECK(m2.passengers.size() == 16 && labels.size() == 16);
    }

    std::puts("[persistence]");
    {
        const char* path = "frs_test.db";
        std::remove(path);
        auto f1 = std::make_shared<FixedClock>(20261204, 600);
        AppHost::Initialize(path, f1);
        size_t count1 = AppHost::Get<FlightService>()->GetAirports().size();
        AppHost::Shutdown();
        AppHost::Initialize(path, f1);
        CHECK(AppHost::Get<FlightService>()->GetAirports().size() == count1);
        CHECK(AppHost::Get<AuthenticationService>()->Login("alice", "alice123").username == "alice");
        AppHost::Shutdown();
        std::remove(path);
        std::remove("frs_test.db-wal");
        std::remove("frs_test.db-shm");
    }

    std::puts("[migration v1 -> v2]");
    {
        DatabaseManager db(":memory:");
        db.Exec("CREATE TABLE Customers (id INTEGER PRIMARY KEY AUTOINCREMENT, first_name TEXT NOT NULL, "
                "last_name TEXT NOT NULL, email TEXT NOT NULL DEFAULT '', phone_number TEXT NOT NULL DEFAULT '', "
                "date_of_birth INTEGER, created_at INTEGER NOT NULL);"
                "CREATE TABLE Users (id INTEGER PRIMARY KEY AUTOINCREMENT, username TEXT);"
                "CREATE TABLE Bookings (id INTEGER PRIMARY KEY AUTOINCREMENT);"
                "INSERT INTO Customers (first_name, last_name, created_at) VALUES ('Old', 'Row', 1);"
                "PRAGMA user_version = 1;");
        FixedClock fc(20261204, 600);
        DatabaseInitializer::Initialize(db, fc, false);
        CHECK(DatabaseInitializer::CurrentVersion(db) == kSchemaVersion);
        auto st = db.Prepare("SELECT created_by FROM Customers WHERE first_name = 'Old'");
        CHECK(st.Step() && st.IsNull(0));
        auto st2 = db.Prepare("SELECT COUNT(*) FROM Support_Messages");
        CHECK(st2.Step() && st2.GetInt(0) == 0);
    }

    std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}

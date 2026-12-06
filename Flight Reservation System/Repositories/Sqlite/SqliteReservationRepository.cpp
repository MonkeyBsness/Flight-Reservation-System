#include "pch.h"
#include "SqliteRepositories.h"

namespace
{
    constexpr const char* kBookingCols =
        "SELECT b.id, b.confirmation_code, b.user_id, b.status, b.created_at, b.hold_expires_at FROM Bookings b ";

    Booking ReadBooking(Statement& st)
    {
        Booking b;
        b.id = st.GetInt(0);
        b.confirmationCode = st.GetText(1);
        b.userId = st.GetInt(2);
        b.status = static_cast<BookingStatus>(st.GetInt(3));
        b.createdAt = st.GetInt(4);
        b.holdExpiresAt = st.GetInt(5);
        return b;
    }

    std::vector<Booking> ReadBookings(Statement& st)
    {
        std::vector<Booking> out;
        while (st.Step()) out.push_back(ReadBooking(st));
        return out;
    }

    constexpr const char* kReservationCols =
        "SELECT id, booking_id, customer_id, reserved_flight_id, seat_class, seat_index, price_cents, status "
        "FROM Reservations ";

    Reservation ReadReservation(Statement& st)
    {
        Reservation r;
        r.id = st.GetInt(0);
        r.bookingId = st.GetInt(1);
        r.customerId = st.GetInt(2);
        r.reservedFlightId = st.GetInt(3);
        r.seatClass = static_cast<SeatClass>(st.GetInt(4));
        r.seatIndex = static_cast<int>(st.GetInt(5));
        r.priceCents = st.GetInt(6);
        r.status = static_cast<ReservationStatus>(st.GetInt(7));
        return r;
    }

    std::vector<Reservation> ReadReservations(Statement& st)
    {
        std::vector<Reservation> out;
        while (st.Step()) out.push_back(ReadReservation(st));
        return out;
    }
}

int64_t SqliteReservationRepository::AddBooking(const Booking& b)
{
    auto st = m_db->Prepare(
        "INSERT INTO Bookings (confirmation_code, user_id, status, created_at, hold_expires_at) "
        "VALUES (?1, ?2, ?3, ?4, ?5)");
    st.BindText(1, b.confirmationCode);
    st.BindInt(2, b.userId);
    st.BindInt(3, static_cast<int>(b.status));
    st.BindInt(4, b.createdAt);
    st.BindInt(5, b.holdExpiresAt);
    st.Step();
    return m_db->LastInsertRowId();
}

std::optional<Booking> SqliteReservationRepository::FindBookingById(int64_t id)
{
    auto st = m_db->Prepare((std::string(kBookingCols) + "WHERE b.id = ?1").c_str());
    st.BindInt(1, id);
    if (st.Step()) return ReadBooking(st);
    return std::nullopt;
}

std::optional<Booking> SqliteReservationRepository::FindBookingByCode(const std::string& code)
{
    auto st = m_db->Prepare((std::string(kBookingCols) + "WHERE b.confirmation_code = ?1 COLLATE NOCASE").c_str());
    st.BindText(1, code);
    if (st.Step()) return ReadBooking(st);
    return std::nullopt;
}

bool SqliteReservationRepository::ConfirmationCodeExists(const std::string& code)
{
    auto st = m_db->Prepare("SELECT 1 FROM Bookings WHERE confirmation_code = ?1 COLLATE NOCASE");
    st.BindText(1, code);
    return st.Step();
}

void SqliteReservationRepository::UpdateBookingStatus(int64_t id, BookingStatus status)
{
    auto st = m_db->Prepare("UPDATE Bookings SET status = ?2 WHERE id = ?1");
    st.BindInt(1, id);
    st.BindInt(2, static_cast<int>(status));
    st.Step();
}

std::vector<Booking> SqliteReservationRepository::FindBookingsForUser(int64_t userId, int64_t selfCustomerId)
{
    auto st = m_db->Prepare((std::string(kBookingCols) +
        "WHERE b.user_id = ?1 "
        "   OR EXISTS (SELECT 1 FROM Reservations r WHERE r.booking_id = b.id AND r.customer_id = ?2) "
        "ORDER BY b.created_at DESC, b.id DESC").c_str());
    st.BindInt(1, userId);
    st.BindInt(2, selfCustomerId);
    return ReadBookings(st);
}

std::vector<Booking> SqliteReservationRepository::FindBookingsForCustomer(int64_t customerId)
{
    auto st = m_db->Prepare((std::string(kBookingCols) +
        "WHERE EXISTS (SELECT 1 FROM Reservations r WHERE r.booking_id = b.id AND r.customer_id = ?1) "
        "ORDER BY b.created_at DESC, b.id DESC").c_str());
    st.BindInt(1, customerId);
    return ReadBookings(st);
}

std::vector<Booking> SqliteReservationRepository::FindBookingsByPassengerName(const std::string& keyword, int limit)
{
    auto st = m_db->Prepare((std::string(kBookingCols) +
        "WHERE EXISTS (SELECT 1 FROM Reservations r JOIN Customers c ON c.id = r.customer_id "
        "              WHERE r.booking_id = b.id "
        "                AND instr(lower(c.first_name || ' ' || c.last_name), lower(?1)) > 0) "
        "ORDER BY b.created_at DESC, b.id DESC LIMIT ?2").c_str());
    st.BindText(1, keyword);
    st.BindInt(2, limit);
    return ReadBookings(st);
}

std::vector<Booking> SqliteReservationRepository::FindRecentBookings(int limit)
{
    auto st = m_db->Prepare((std::string(kBookingCols) + "ORDER BY b.created_at DESC, b.id DESC LIMIT ?1").c_str());
    st.BindInt(1, limit);
    return ReadBookings(st);
}

int64_t SqliteReservationRepository::AddReservation(const Reservation& r)
{
    auto st = m_db->Prepare(
        "INSERT INTO Reservations (booking_id, customer_id, reserved_flight_id, seat_class, seat_index, "
        "                          price_cents, status) VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7)");
    st.BindInt(1, r.bookingId);
    st.BindInt(2, r.customerId);
    st.BindInt(3, r.reservedFlightId);
    st.BindInt(4, static_cast<int>(r.seatClass));
    st.BindInt(5, r.seatIndex);
    st.BindInt(6, r.priceCents);
    st.BindInt(7, static_cast<int>(r.status));
    st.Step();
    return m_db->LastInsertRowId();
}

std::optional<Reservation> SqliteReservationRepository::FindReservationById(int64_t id)
{
    auto st = m_db->Prepare((std::string(kReservationCols) + "WHERE id = ?1").c_str());
    st.BindInt(1, id);
    if (st.Step()) return ReadReservation(st);
    return std::nullopt;
}

std::vector<Reservation> SqliteReservationRepository::FindReservationsByBooking(int64_t bookingId)
{
    auto st = m_db->Prepare((std::string(kReservationCols) + "WHERE booking_id = ?1 ORDER BY id").c_str());
    st.BindInt(1, bookingId);
    return ReadReservations(st);
}

std::vector<Reservation> SqliteReservationRepository::FindActiveReservationsByInstance(int64_t instanceId)
{
    auto st = m_db->Prepare((std::string(kReservationCols) +
        "WHERE reserved_flight_id = ?1 AND status IN (0, 1) ORDER BY seat_index").c_str());
    st.BindInt(1, instanceId);
    return ReadReservations(st);
}

void SqliteReservationRepository::UpdateReservation(const Reservation& r)
{
    auto st = m_db->Prepare(
        "UPDATE Reservations SET customer_id = ?2, reserved_flight_id = ?3, seat_class = ?4, seat_index = ?5, "
        "       price_cents = ?6, status = ?7 WHERE id = ?1");
    st.BindInt(1, r.id);
    st.BindInt(2, r.customerId);
    st.BindInt(3, r.reservedFlightId);
    st.BindInt(4, static_cast<int>(r.seatClass));
    st.BindInt(5, r.seatIndex);
    st.BindInt(6, r.priceCents);
    st.BindInt(7, static_cast<int>(r.status));
    st.Step();
}

std::vector<int> SqliteReservationRepository::FindTakenSeats(int64_t instanceId)
{
    auto st = m_db->Prepare(
        "SELECT seat_index FROM Reservations WHERE reserved_flight_id = ?1 AND status IN (0, 1)");
    st.BindInt(1, instanceId);
    std::vector<int> out;
    while (st.Step()) out.push_back(static_cast<int>(st.GetInt(0)));
    return out;
}

std::vector<int32_t> SqliteReservationRepository::FindDatesWithActiveReservations(int64_t flightId, int32_t fromDate)
{
    auto st = m_db->Prepare(
        "SELECT DISTINCT rf.departure_date FROM Reserved_Flights rf "
        "JOIN Reservations r ON r.reserved_flight_id = rf.id "
        "WHERE rf.flight_id = ?1 AND rf.departure_date >= ?2 AND r.status IN (0, 1) "
        "ORDER BY rf.departure_date");
    st.BindInt(1, flightId);
    st.BindInt(2, fromDate);
    std::vector<int32_t> out;
    while (st.Step()) out.push_back(static_cast<int32_t>(st.GetInt(0)));
    return out;
}

std::vector<int64_t> SqliteReservationRepository::ExpireStaleHolds(int64_t nowUnix)
{
    std::vector<int64_t> ids;
    {
        auto st = m_db->Prepare("SELECT id FROM Bookings WHERE status = 0 AND hold_expires_at <= ?1");
        st.BindInt(1, nowUnix);
        while (st.Step()) ids.push_back(st.GetInt(0));
    }
    if (ids.empty()) return ids;

    auto upB = m_db->Prepare("UPDATE Bookings SET status = 3 WHERE id = ?1");
    auto upR = m_db->Prepare("UPDATE Reservations SET status = 3 WHERE booking_id = ?1 AND status = 0");
    for (int64_t id : ids)
    {
        upB.Reset(); upB.BindInt(1, id); upB.Step();
        upR.Reset(); upR.BindInt(1, id); upR.Step();
    }
    return ids;
}

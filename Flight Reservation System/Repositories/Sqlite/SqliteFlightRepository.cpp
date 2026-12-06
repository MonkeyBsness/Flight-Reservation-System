#include "pch.h"
#include "SqliteRepositories.h"

namespace
{
    constexpr const char* kFlightCols =
        "SELECT id, flight_number, airline, from_airport, to_airport, departure_time, duration_min, "
        "       days_of_week, aircraft_type, base_fare_cents, valid_from, valid_to, is_active FROM Flights ";

    Flight ReadFlight(Statement& st)
    {
        Flight f;
        f.id = st.GetInt(0);
        f.flightNumber = st.GetText(1);
        f.airlineCode = st.GetText(2);
        f.fromAirport = st.GetText(3);
        f.toAirport = st.GetText(4);
        f.departureMinutes = static_cast<int>(st.GetInt(5));
        f.durationMinutes = static_cast<int>(st.GetInt(6));
        f.daysOfWeek = static_cast<uint8_t>(st.GetInt(7));
        f.aircraftType = st.GetText(8);
        f.baseFareCents = st.GetInt(9);
        f.validFrom = static_cast<int32_t>(st.GetInt(10));
        if (!st.IsNull(11)) f.validTo = static_cast<int32_t>(st.GetInt(11));
        f.isActive = st.GetInt(12) != 0;
        return f;
    }

    std::vector<Flight> ReadFlights(Statement& st)
    {
        std::vector<Flight> out;
        while (st.Step()) out.push_back(ReadFlight(st));
        return out;
    }

    void BindFlight(Statement& st, const Flight& f)
    {
        st.BindText(1, f.flightNumber);
        st.BindText(2, f.airlineCode);
        st.BindText(3, f.fromAirport);
        st.BindText(4, f.toAirport);
        st.BindInt(5, f.departureMinutes);
        st.BindInt(6, f.durationMinutes);
        st.BindInt(7, f.daysOfWeek);
        st.BindText(8, f.aircraftType);
        st.BindInt(9, f.baseFareCents);
        st.BindInt(10, f.validFrom);
        st.BindOptionalInt(11, f.validTo);
        st.BindInt(12, f.isActive ? 1 : 0);
    }

    FlightInstance ReadInstance(Statement& st)
    {
        FlightInstance i;
        i.id = st.GetInt(0);
        i.flightId = st.GetInt(1);
        i.departureDate = static_cast<int32_t>(st.GetInt(2));
        i.status = static_cast<FlightInstanceStatus>(st.GetInt(3));
        return i;
    }

    constexpr const char* kInstanceCols = "SELECT id, flight_id, departure_date, status FROM Reserved_Flights ";
}

int64_t SqliteFlightRepository::Add(const Flight& f)
{
    auto st = m_db->Prepare(
        "INSERT INTO Flights (flight_number, airline, from_airport, to_airport, departure_time, duration_min, "
        "                     days_of_week, aircraft_type, base_fare_cents, valid_from, valid_to, is_active) "
        "VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11, ?12)");
    BindFlight(st, f);
    st.Step();
    return m_db->LastInsertRowId();
}

bool SqliteFlightRepository::Update(const Flight& f)
{
    auto st = m_db->Prepare(
        "UPDATE Flights SET flight_number = ?1, airline = ?2, from_airport = ?3, to_airport = ?4, "
        "       departure_time = ?5, duration_min = ?6, days_of_week = ?7, aircraft_type = ?8, "
        "       base_fare_cents = ?9, valid_from = ?10, valid_to = ?11, is_active = ?12 "
        "WHERE id = ?13");
    BindFlight(st, f);
    st.BindInt(13, f.id);
    st.Step();
    return m_db->Changes() > 0;
}

bool SqliteFlightRepository::Remove(int64_t id)
{
    auto st = m_db->Prepare("DELETE FROM Flights WHERE id = ?1");
    st.BindInt(1, id);
    st.Step();
    return m_db->Changes() > 0;
}

std::optional<Flight> SqliteFlightRepository::FindById(int64_t id)
{
    auto st = m_db->Prepare((std::string(kFlightCols) + "WHERE id = ?1").c_str());
    st.BindInt(1, id);
    if (st.Step()) return ReadFlight(st);
    return std::nullopt;
}

std::vector<Flight> SqliteFlightRepository::FindAll(bool activeOnly)
{
    auto st = m_db->Prepare((std::string(kFlightCols) +
        (activeOnly ? "WHERE is_active = 1 " : "") +
        "ORDER BY from_airport, to_airport, departure_time").c_str());
    return ReadFlights(st);
}

std::vector<Flight> SqliteFlightRepository::FindByFlightNumber(const std::string& flightNumber)
{
    auto st = m_db->Prepare((std::string(kFlightCols) +
        "WHERE flight_number = ?1 COLLATE NOCASE ORDER BY valid_from").c_str());
    st.BindText(1, flightNumber);
    return ReadFlights(st);
}

std::vector<Flight> SqliteFlightRepository::FindByRoute(const std::string& from, const std::string& to,
                                                        const std::optional<std::string>& airline)
{
    auto st = m_db->Prepare((std::string(kFlightCols) +
        "WHERE from_airport = ?1 AND to_airport = ?2 AND is_active = 1 "
        "  AND (?3 IS NULL OR airline = ?3) "
        "ORDER BY departure_time").c_str());
    st.BindText(1, from);
    st.BindText(2, to);
    st.BindOptionalText(3, airline);
    return ReadFlights(st);
}

std::vector<Flight> SqliteFlightRepository::FindDepartingFrom(const std::string& from)
{
    auto st = m_db->Prepare((std::string(kFlightCols) +
        "WHERE from_airport = ?1 AND is_active = 1 ORDER BY departure_time").c_str());
    st.BindText(1, from);
    return ReadFlights(st);
}

std::vector<std::string> SqliteFlightRepository::FindDestinationCodes(const std::string& from, int32_t onOrAfter)
{
    auto st = m_db->Prepare(
        "SELECT DISTINCT to_airport FROM Flights "
        "WHERE from_airport = ?1 AND is_active = 1 AND (valid_to IS NULL OR valid_to >= ?2) "
        "ORDER BY to_airport");
    st.BindText(1, from);
    st.BindInt(2, onOrAfter);
    std::vector<std::string> out;
    while (st.Step()) out.push_back(st.GetText(0));
    return out;
}

std::optional<FlightInstance> SqliteFlightRepository::FindInstance(int64_t flightId, int32_t date)
{
    auto st = m_db->Prepare((std::string(kInstanceCols) + "WHERE flight_id = ?1 AND departure_date = ?2").c_str());
    st.BindInt(1, flightId);
    st.BindInt(2, date);
    if (st.Step()) return ReadInstance(st);
    return std::nullopt;
}

std::optional<FlightInstance> SqliteFlightRepository::FindInstanceById(int64_t instanceId)
{
    auto st = m_db->Prepare((std::string(kInstanceCols) + "WHERE id = ?1").c_str());
    st.BindInt(1, instanceId);
    if (st.Step()) return ReadInstance(st);
    return std::nullopt;
}

FlightInstance SqliteFlightRepository::GetOrCreateInstance(int64_t flightId, int32_t date)
{
    auto st = m_db->Prepare(
        "INSERT OR IGNORE INTO Reserved_Flights (flight_id, departure_date, status) VALUES (?1, ?2, 0)");
    st.BindInt(1, flightId);
    st.BindInt(2, date);
    st.Step();
    return *FindInstance(flightId, date);
}

void SqliteFlightRepository::SetInstanceStatus(int64_t instanceId, FlightInstanceStatus status)
{
    auto st = m_db->Prepare("UPDATE Reserved_Flights SET status = ?2 WHERE id = ?1");
    st.BindInt(1, instanceId);
    st.BindInt(2, static_cast<int>(status));
    st.Step();
}

std::vector<FlightInstance> SqliteFlightRepository::FindInstances(int64_t flightId, int32_t fromDate)
{
    auto st = m_db->Prepare((std::string(kInstanceCols) +
        "WHERE flight_id = ?1 AND departure_date >= ?2 ORDER BY departure_date").c_str());
    st.BindInt(1, flightId);
    st.BindInt(2, fromDate);
    std::vector<FlightInstance> out;
    while (st.Step()) out.push_back(ReadInstance(st));
    return out;
}

bool SqliteFlightRepository::HasInstances(int64_t flightId)
{
    auto st = m_db->Prepare("SELECT 1 FROM Reserved_Flights WHERE flight_id = ?1 LIMIT 1");
    st.BindInt(1, flightId);
    return st.Step();
}

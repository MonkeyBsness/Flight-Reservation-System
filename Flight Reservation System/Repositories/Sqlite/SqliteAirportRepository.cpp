#include "pch.h"
#include "SqliteRepositories.h"

namespace
{
    Airport ReadAirport(Statement& st)
    {
        Airport a;
        a.code = st.GetText(0);
        a.name = st.GetText(1);
        a.city = st.GetText(2);
        a.country = st.GetText(3);
        a.utcOffsetMinutes = static_cast<int>(st.GetInt(4));
        return a;
    }

    constexpr const char* kAirportCols = "SELECT code, name, city, country, utc_offset_min FROM Airports ";

    std::vector<CabinSection> ReadCabins(Statement& st)
    {
        std::vector<CabinSection> cabins;
        while (st.Step())
        {
            CabinSection c;
            c.seatClass = static_cast<SeatClass>(st.GetInt(0));
            c.firstRow = static_cast<int>(st.GetInt(1));
            c.lastRow = static_cast<int>(st.GetInt(2));
            c.seatLayout = st.GetText(3);
            cabins.push_back(c);
        }
        return cabins;
    }
}

std::vector<Airport> SqliteAirportRepository::GetAll()
{
    auto st = m_db->Prepare((std::string(kAirportCols) + "ORDER BY city, code").c_str());
    std::vector<Airport> out;
    while (st.Step()) out.push_back(ReadAirport(st));
    return out;
}

std::optional<Airport> SqliteAirportRepository::FindByCode(const std::string& code)
{
    auto st = m_db->Prepare((std::string(kAirportCols) + "WHERE code = ?1 COLLATE NOCASE").c_str());
    st.BindText(1, code);
    if (st.Step()) return ReadAirport(st);
    return std::nullopt;
}

std::vector<Airport> SqliteAirportRepository::Search(const std::string& keyword, int limit)
{
    auto st = m_db->Prepare((std::string(kAirportCols) +
        "WHERE instr(lower(code), lower(?1)) > 0 OR instr(lower(city), lower(?1)) > 0 "
        "   OR instr(lower(name), lower(?1)) > 0 "
        "ORDER BY lower(code) = lower(?1) DESC, instr(lower(code), lower(?1)) = 1 DESC, "
        "         instr(lower(city), lower(?1)) = 1 DESC, city, code "
        "LIMIT ?2").c_str());
    st.BindText(1, keyword);
    st.BindInt(2, limit);
    std::vector<Airport> out;
    while (st.Step()) out.push_back(ReadAirport(st));
    return out;
}

std::vector<Airport> SqliteAirportRepository::FindByCodes(const std::vector<std::string>& codes)
{
    if (codes.empty()) return {};
    std::string sql = std::string(kAirportCols) + "WHERE code IN (";
    for (size_t i = 0; i < codes.size(); ++i) sql += (i ? ",?" : "?");
    sql += ") ORDER BY city, code";
    auto st = m_db->Prepare(sql.c_str());
    for (size_t i = 0; i < codes.size(); ++i) st.BindText(static_cast<int>(i + 1), codes[i]);
    std::vector<Airport> out;
    while (st.Step()) out.push_back(ReadAirport(st));
    return out;
}

void SqliteAirportRepository::Add(const Airport& a)
{
    auto st = m_db->Prepare(
        "INSERT INTO Airports (code, name, city, country, utc_offset_min) VALUES (?1, ?2, ?3, ?4, ?5)");
    st.BindText(1, a.code);
    st.BindText(2, a.name);
    st.BindText(3, a.city);
    st.BindText(4, a.country);
    st.BindInt(5, a.utcOffsetMinutes);
    st.Step();
}

bool SqliteAirportRepository::Update(const Airport& a)
{
    auto st = m_db->Prepare(
        "UPDATE Airports SET name = ?2, city = ?3, country = ?4, utc_offset_min = ?5 WHERE code = ?1");
    st.BindText(1, a.code);
    st.BindText(2, a.name);
    st.BindText(3, a.city);
    st.BindText(4, a.country);
    st.BindInt(5, a.utcOffsetMinutes);
    st.Step();
    return m_db->Changes() > 0;
}

bool SqliteAirportRepository::Remove(const std::string& code)
{
    auto st = m_db->Prepare("DELETE FROM Airports WHERE code = ?1");
    st.BindText(1, code);
    st.Step();
    return m_db->Changes() > 0;
}

bool SqliteAirportRepository::IsInUse(const std::string& code)
{
    auto st = m_db->Prepare("SELECT 1 FROM Flights WHERE from_airport = ?1 OR to_airport = ?1 LIMIT 1");
    st.BindText(1, code);
    return st.Step();
}

std::vector<Airline> SqliteAirlineRepository::GetAll()
{
    auto st = m_db->Prepare("SELECT code, name FROM Airlines ORDER BY name");
    std::vector<Airline> out;
    while (st.Step()) out.push_back(Airline{ st.GetText(0), st.GetText(1) });
    return out;
}

std::optional<Airline> SqliteAirlineRepository::FindByCode(const std::string& code)
{
    auto st = m_db->Prepare("SELECT code, name FROM Airlines WHERE code = ?1 COLLATE NOCASE");
    st.BindText(1, code);
    if (st.Step()) return Airline{ st.GetText(0), st.GetText(1) };
    return std::nullopt;
}

void SqliteAirlineRepository::Add(const Airline& a)
{
    auto st = m_db->Prepare("INSERT INTO Airlines (code, name) VALUES (?1, ?2)");
    st.BindText(1, a.code);
    st.BindText(2, a.name);
    st.Step();
}

bool SqliteAirlineRepository::Update(const Airline& a)
{
    auto st = m_db->Prepare("UPDATE Airlines SET name = ?2 WHERE code = ?1");
    st.BindText(1, a.code);
    st.BindText(2, a.name);
    st.Step();
    return m_db->Changes() > 0;
}

bool SqliteAirlineRepository::Remove(const std::string& code)
{
    auto st = m_db->Prepare("DELETE FROM Airlines WHERE code = ?1");
    st.BindText(1, code);
    st.Step();
    return m_db->Changes() > 0;
}

bool SqliteAirlineRepository::IsInUse(const std::string& code)
{
    auto st = m_db->Prepare("SELECT 1 FROM Flights WHERE airline = ?1 LIMIT 1");
    st.BindText(1, code);
    return st.Step();
}

std::vector<CabinSection> SqliteAircraftTypeRepository::LoadCabins(const std::string& code)
{
    auto st = m_db->Prepare(
        "SELECT seat_class, first_row, last_row, seat_layout FROM Cabin_Sections "
        "WHERE aircraft_type = ?1 ORDER BY first_row");
    st.BindText(1, code);
    return ReadCabins(st);
}

void SqliteAircraftTypeRepository::InsertCabins(const AircraftType& type)
{
    auto st = m_db->Prepare(
        "INSERT INTO Cabin_Sections (aircraft_type, seat_class, first_row, last_row, seat_layout) "
        "VALUES (?1, ?2, ?3, ?4, ?5)");
    for (const auto& c : type.cabins)
    {
        st.Reset();
        st.BindText(1, type.code);
        st.BindInt(2, static_cast<int>(c.seatClass));
        st.BindInt(3, c.firstRow);
        st.BindInt(4, c.lastRow);
        st.BindText(5, c.seatLayout);
        st.Step();
    }
}

std::vector<AircraftType> SqliteAircraftTypeRepository::GetAll()
{
    std::vector<AircraftType> out;
    {
        auto st = m_db->Prepare("SELECT code, name FROM Aircraft_Types ORDER BY code");
        while (st.Step())
        {
            AircraftType t;
            t.code = st.GetText(0);
            t.name = st.GetText(1);
            out.push_back(std::move(t));
        }
    }
    for (auto& t : out) t.cabins = LoadCabins(t.code);
    return out;
}

std::optional<AircraftType> SqliteAircraftTypeRepository::FindByCode(const std::string& code)
{
    AircraftType t;
    {
        auto st = m_db->Prepare("SELECT code, name FROM Aircraft_Types WHERE code = ?1 COLLATE NOCASE");
        st.BindText(1, code);
        if (!st.Step()) return std::nullopt;
        t.code = st.GetText(0);
        t.name = st.GetText(1);
    }
    t.cabins = LoadCabins(t.code);
    return t;
}

void SqliteAircraftTypeRepository::Add(const AircraftType& type)
{
    auto st = m_db->Prepare("INSERT INTO Aircraft_Types (code, name) VALUES (?1, ?2)");
    st.BindText(1, type.code);
    st.BindText(2, type.name);
    st.Step();
    InsertCabins(type);
}

bool SqliteAircraftTypeRepository::Update(const AircraftType& type)
{
    auto st = m_db->Prepare("UPDATE Aircraft_Types SET name = ?2 WHERE code = ?1");
    st.BindText(1, type.code);
    st.BindText(2, type.name);
    st.Step();
    if (m_db->Changes() == 0) return false;

    auto del = m_db->Prepare("DELETE FROM Cabin_Sections WHERE aircraft_type = ?1");
    del.BindText(1, type.code);
    del.Step();
    InsertCabins(type);
    return true;
}

bool SqliteAircraftTypeRepository::Remove(const std::string& code)
{
    auto st = m_db->Prepare("DELETE FROM Aircraft_Types WHERE code = ?1");
    st.BindText(1, code);
    st.Step();
    return m_db->Changes() > 0;
}

bool SqliteAircraftTypeRepository::IsInUse(const std::string& code)
{
    auto st = m_db->Prepare("SELECT 1 FROM Flights WHERE aircraft_type = ?1 LIMIT 1");
    st.BindText(1, code);
    return st.Step();
}

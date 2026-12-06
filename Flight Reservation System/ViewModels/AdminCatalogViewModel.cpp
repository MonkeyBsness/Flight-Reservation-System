#include "pch.h"
#include "AdminCatalogViewModel.h"
#if __has_include("AdminCatalogViewModel.g.cpp")
#include "AdminCatalogViewModel.g.cpp"
#endif

#include "../Services/Headers/FlightManagementService.h"
#include "../Services/Headers/FlightService.h"
#include "../Services/Headers/SeatLayoutService.h"

#include <cctype>
#include <sstream>

namespace
{
    std::string FormatOffset(int minutes)
    {
        std::string sign = minutes < 0 ? "-" : "+";
        int m = minutes < 0 ? -minutes : minutes;
        std::string mm = std::to_string(m % 60);
        if (mm.size() < 2) mm = "0" + mm;
        return sign + std::to_string(m / 60) + ":" + mm;
    }

    std::optional<int> ParseOffset(std::string text)
    {
        text = Ui::Trim(text);
        if (Ui::Lower(text).rfind("utc", 0) == 0) text = text.substr(3);
        if (text.empty()) return std::nullopt;
        int sign = 1;
        if (text[0] == '+' || text[0] == '-') { sign = text[0] == '-' ? -1 : 1; text = text.substr(1); }
        if (text.empty()) return std::nullopt;
        int hours = 0, minutes = 0;
        auto colon = text.find(':');
        auto dot = text.find('.');
        auto digits = [](std::string const& s) {
            if (s.empty() || s.size() > 2) return false;
            for (char c : s) if (!std::isdigit(static_cast<unsigned char>(c))) return false;
            return true;
        };
        if (colon != std::string::npos)
        {
            std::string h = text.substr(0, colon), m = text.substr(colon + 1);
            if (!digits(h) || !digits(m)) return std::nullopt;
            hours = std::stoi(h);
            minutes = std::stoi(m);
        }
        else if (dot != std::string::npos)
        {
            std::string h = text.substr(0, dot), f = text.substr(dot + 1);
            if (!digits(h) || !digits(f)) return std::nullopt;
            hours = std::stoi(h);
            minutes = static_cast<int>(std::stod("0." + f) * 60 + 0.5);
        }
        else
        {
            if (!digits(text)) return std::nullopt;
            hours = std::stoi(text);
        }
        if (minutes >= 60) return std::nullopt;
        return sign * (hours * 60 + minutes);
    }

    std::string CabinsText(AircraftType const& t)
    {
        std::string text;
        for (auto const& c : t.cabins)
        {
            if (!text.empty()) text += "\r";
            text += ::ToString(c.seatClass) + " " + std::to_string(c.firstRow) + "-" + std::to_string(c.lastRow) + " " +
                    c.seatLayout;
        }
        return text;
    }

    std::vector<CabinSection> ParseCabins(std::string const& text)
    {
        std::vector<CabinSection> cabins;
        std::string line;
        auto flush = [&](std::string const& raw) {
            std::istringstream in(Ui::Trim(raw));
            std::vector<std::string> tokens;
            for (std::string token; in >> token;) tokens.push_back(token);
            if (tokens.empty()) return;
            if (tokens.size() < 3) throw ValidationError("Each cabin line needs: class, rows and layout, e.g. \"Economy 4-30 ABC-DEF\".");

            std::string className;
            for (size_t i = 0; i + 2 < tokens.size(); ++i) className += Ui::Lower(tokens[i]);
            CabinSection c;
            if (className == "economy") c.seatClass = SeatClass::Economy;
            else if (className == "premium" || className == "premiumeconomy") c.seatClass = SeatClass::PremiumEconomy;
            else if (className == "business") c.seatClass = SeatClass::Business;
            else if (className == "first") c.seatClass = SeatClass::First;
            else throw ValidationError("Unknown cabin class \"" + className + "\". Use Economy, Premium Economy, Business or First.");

            std::string rows = tokens[tokens.size() - 2];
            auto dash = rows.find('-');
            try
            {
                c.firstRow = std::stoi(rows.substr(0, dash));
                c.lastRow = dash == std::string::npos ? c.firstRow : std::stoi(rows.substr(dash + 1));
            }
            catch (...)
            {
                throw ValidationError("Rows must look like 4-30.");
            }
            c.seatLayout = tokens.back();
            cabins.push_back(c);
        };
        for (char ch : text)
        {
            if (ch == '\r' || ch == '\n' || ch == ';') { flush(line); line.clear(); }
            else line += ch;
        }
        flush(line);
        return cabins;
    }
}

namespace winrt::Flight_Reservation_System::implementation
{
    AdminCatalogViewModel::AdminCatalogViewModel()
    {
        LoadAll();
    }

    void AdminCatalogViewModel::LoadAll()
    {
        auto error = Ui::Try([&] {
            auto flights = AppHost::Get<FlightService>();
            m_airports = flights->GetAirports();
            m_airlines = flights->GetAirlines();
            m_types = AppHost::Get<FlightManagementService>()->GetAircraftTypes();
        });

        std::vector<std::string> airports, airlines, types;
        for (auto const& a : m_airports)
            airports.push_back(Ui::Pad(a.code, 5) + Ui::Pad(a.city, 14) + Ui::Pad("UTC" + FormatOffset(a.utcOffsetMinutes), 11) +
                               Ui::Pad(a.country, 16) + a.name);
        for (auto const& a : m_airlines) airlines.push_back(Ui::Pad(a.code, 4) + a.name);
        for (auto const& t : m_types)
        {
            std::string cabins;
            for (auto const& c : t.cabins)
                cabins += (cabins.empty() ? "" : ", ") + ::ToString(c.seatClass) + " " + std::to_string(c.SeatCount());
            types.push_back(Ui::Pad(t.code, 6) + Ui::Pad(t.name, 26) +
                            Ui::Pad(std::to_string(SeatLayoutService::TotalSeats(t)) + " seats", 11) + cabins);
        }

        SetAirportIndex(-1);
        SetAirlineIndex(-1);
        SetAircraftIndex(-1);
        Ui::Fill(m_airportItems, airports);
        Ui::Fill(m_airlineItems, airlines);
        Ui::Fill(m_aircraftItems, types);
        if (!error.empty()) SetStatus(Ui::H(error));
    }

    void AdminCatalogViewModel::AirportIndex(int32_t value)
    {
        if (value == m_airportIndex) return;
        m_airportIndex = value;
        if (value < 0 || value >= static_cast<int32_t>(m_airports.size())) return;
        auto const& a = m_airports[value];
        SetAirportCode(Ui::H(a.code));
        SetAirportName(Ui::H(a.name));
        SetAirportCity(Ui::H(a.city));
        SetAirportCountry(Ui::H(a.country));
        SetAirportUtcOffset(Ui::H(FormatOffset(a.utcOffsetMinutes)));
    }

    void AdminCatalogViewModel::NewAirport()
    {
        SetAirportIndex(-1);
        SetAirportCode(L"");
        SetAirportName(L"");
        SetAirportCity(L"");
        SetAirportCountry(L"");
        SetAirportUtcOffset(L"");
    }

    void AdminCatalogViewModel::SaveAirport()
    {
        auto offset = ParseOffset(Ui::S(m_airportUtcOffset));
        if (!offset) { SetStatus(L"UTC offset must look like -7, -7:00 or +5:30."); return; }
        Airport a;
        a.code = Ui::S(m_airportCode);
        a.name = Ui::S(m_airportName);
        a.city = Ui::S(m_airportCity);
        a.country = Ui::S(m_airportCountry);
        a.utcOffsetMinutes = *offset;

        bool editing = m_airportIndex >= 0 && m_airportIndex < static_cast<int32_t>(m_airports.size()) &&
                       Ui::Lower(m_airports[m_airportIndex].code) == Ui::Lower(Ui::Trim(a.code));
        auto error = Ui::Try([&] {
            auto admin = AppHost::Get<FlightManagementService>();
            if (editing) admin->UpdateAirport(a); else admin->AddAirport(a);
        });
        if (!error.empty()) { SetStatus(Ui::H(error)); return; }
        LoadAll();
        NewAirport();
        SetStatus(Ui::H(editing ? "Airport updated." : "Airport added."));
    }

    void AdminCatalogViewModel::RemoveAirport()
    {
        if (m_airportIndex < 0 || m_airportIndex >= static_cast<int32_t>(m_airports.size()))
        {
            SetStatus(L"Select an airport first.");
            return;
        }
        std::string code = m_airports[m_airportIndex].code;
        auto error = Ui::Try([&] { AppHost::Get<FlightManagementService>()->RemoveAirport(code); });
        if (!error.empty()) { SetStatus(Ui::H(error)); return; }
        LoadAll();
        NewAirport();
        SetStatus(Ui::H("Airport " + code + " removed."));
    }

    void AdminCatalogViewModel::AirlineIndex(int32_t value)
    {
        if (value == m_airlineIndex) return;
        m_airlineIndex = value;
        if (value < 0 || value >= static_cast<int32_t>(m_airlines.size())) return;
        SetAirlineCode(Ui::H(m_airlines[value].code));
        SetAirlineName(Ui::H(m_airlines[value].name));
    }

    void AdminCatalogViewModel::NewAirline()
    {
        SetAirlineIndex(-1);
        SetAirlineCode(L"");
        SetAirlineName(L"");
    }

    void AdminCatalogViewModel::SaveAirline()
    {
        Airline a;
        a.code = Ui::S(m_airlineCode);
        a.name = Ui::S(m_airlineName);
        bool editing = m_airlineIndex >= 0 && m_airlineIndex < static_cast<int32_t>(m_airlines.size()) &&
                       Ui::Lower(m_airlines[m_airlineIndex].code) == Ui::Lower(Ui::Trim(a.code));
        auto error = Ui::Try([&] {
            auto admin = AppHost::Get<FlightManagementService>();
            if (editing) admin->UpdateAirline(a); else admin->AddAirline(a);
        });
        if (!error.empty()) { SetStatus(Ui::H(error)); return; }
        LoadAll();
        NewAirline();
        SetStatus(Ui::H(editing ? "Airline updated." : "Airline added."));
    }

    void AdminCatalogViewModel::RemoveAirline()
    {
        if (m_airlineIndex < 0 || m_airlineIndex >= static_cast<int32_t>(m_airlines.size()))
        {
            SetStatus(L"Select an airline first.");
            return;
        }
        std::string code = m_airlines[m_airlineIndex].code;
        auto error = Ui::Try([&] { AppHost::Get<FlightManagementService>()->RemoveAirline(code); });
        if (!error.empty()) { SetStatus(Ui::H(error)); return; }
        LoadAll();
        NewAirline();
        SetStatus(Ui::H("Airline " + code + " removed."));
    }

    void AdminCatalogViewModel::AircraftIndex(int32_t value)
    {
        if (value == m_aircraftIndex) return;
        m_aircraftIndex = value;
        if (value < 0 || value >= static_cast<int32_t>(m_types.size())) return;
        auto const& t = m_types[value];
        SetAircraftCode(Ui::H(t.code));
        SetAircraftName(Ui::H(t.name));
        SetAircraftCabins(Ui::H(CabinsText(t)));
    }

    void AdminCatalogViewModel::NewAircraft()
    {
        SetAircraftIndex(-1);
        SetAircraftCode(L"");
        SetAircraftName(L"");
        SetAircraftCabins(L"Business 1-3 AC-DF\rEconomy 4-30 ABC-DEF");
    }

    void AdminCatalogViewModel::SaveAircraft()
    {
        AircraftType t;
        t.code = Ui::S(m_aircraftCode);
        t.name = Ui::S(m_aircraftName);
        bool editing = m_aircraftIndex >= 0 && m_aircraftIndex < static_cast<int32_t>(m_types.size()) &&
                       Ui::Lower(m_types[m_aircraftIndex].code) == Ui::Lower(Ui::Trim(t.code));
        auto error = Ui::Try([&] {
            t.cabins = ParseCabins(Ui::S(m_aircraftCabins));
            auto admin = AppHost::Get<FlightManagementService>();
            if (editing) admin->UpdateAircraftType(t); else admin->AddAircraftType(t);
        });
        if (!error.empty()) { SetStatus(Ui::H(error)); return; }
        LoadAll();
        NewAircraft();
        SetStatus(Ui::H(editing ? "Aircraft type updated." : "Aircraft type added."));
    }

    void AdminCatalogViewModel::RemoveAircraft()
    {
        if (m_aircraftIndex < 0 || m_aircraftIndex >= static_cast<int32_t>(m_types.size()))
        {
            SetStatus(L"Select an aircraft type first.");
            return;
        }
        std::string code = m_types[m_aircraftIndex].code;
        auto error = Ui::Try([&] { AppHost::Get<FlightManagementService>()->RemoveAircraftType(code); });
        if (!error.empty()) { SetStatus(Ui::H(error)); return; }
        LoadAll();
        NewAircraft();
        SetStatus(Ui::H("Aircraft type " + code + " removed."));
    }
}

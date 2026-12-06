#include "pch.h"
#include "AdminFlightsViewModel.h"
#if __has_include("AdminFlightsViewModel.g.cpp")
#include "AdminFlightsViewModel.g.cpp"
#endif

#include "../Common/Clock.h"
#include "../Services/Headers/FlightManagementService.h"
#include "../Services/Headers/FlightService.h"

#include <cctype>

namespace
{
    std::optional<int> ParseInt(std::string const& text)
    {
        std::string t = Ui::Trim(text);
        if (t.empty() || t.size() > 9) return std::nullopt;
        for (char c : t)
            if (!std::isdigit(static_cast<unsigned char>(c))) return std::nullopt;
        return std::stoi(t);
    }

    std::optional<int64_t> ParseMoney(std::string const& text)
    {
        std::string t = Ui::Trim(text);
        if (!t.empty() && t[0] == '$') t = t.substr(1);
        auto dot = t.find('.');
        std::string whole = t.substr(0, dot);
        std::string fraction = dot == std::string::npos ? "" : t.substr(dot + 1);
        if (whole.empty() || whole.size() > 7 || fraction.size() > 2) return std::nullopt;
        for (char c : whole + fraction)
            if (!std::isdigit(static_cast<unsigned char>(c))) return std::nullopt;
        while (fraction.size() < 2) fraction += '0';
        return std::stoll(whole) * 100 + std::stoll(fraction);
    }

    std::string PlainMoney(int64_t cents)
    {
        std::string f = std::to_string(cents % 100);
        if (f.size() < 2) f = "0" + f;
        return std::to_string(cents / 100) + "." + f;
    }
}

namespace winrt::Flight_Reservation_System::implementation
{
    AdminFlightsViewModel::AdminFlightsViewModel()
    {
        auto error = Ui::Try([&] {
            auto flights = AppHost::Get<FlightService>();
            m_airlines = flights->GetAirlines();
            m_airports = flights->GetAirports();
            m_aircraftTypes = AppHost::Get<FlightManagementService>()->GetAircraftTypes();
        });
        for (auto const& a : m_airlines) m_airlineOptions.Append(Ui::Box(a.code + " - " + a.name));
        for (auto const& a : m_airports) m_airportOptions.Append(Ui::Box(a.code + " - " + a.city));
        for (auto const& t : m_aircraftTypes) m_aircraftOptions.Append(Ui::Box(t.code + " - " + t.name));

        NewFlight();
        LoadList(0);
        if (!error.empty()) SetStatus(Ui::H(error));
    }

    void AdminFlightsViewModel::LoadList(int64_t keepFlightId)
    {
        std::vector<FlightScheduleView> list;
        auto error = Ui::Try([&] { list = AppHost::Get<FlightService>()->GetSchedules(); });
        m_schedules = list;

        std::vector<std::string> rows;
        for (auto const& s : m_schedules)
        {
            auto const& f = s.flight;
            std::string validity = "from " + DateUtil::Format(f.validFrom) +
                                   (f.validTo ? " to " + DateUtil::Format(*f.validTo) : std::string());
            rows.push_back(Ui::Pad(f.flightNumber, 8) + Ui::Pad(f.fromAirport + "->" + f.toAirport, 9) +
                           Ui::Pad(TimeUtil::Format(f.departureMinutes), 7) +
                           Ui::Pad(TimeUtil::FormatDuration(f.durationMinutes), 9) + Ui::Pad(s.daysText, 22) +
                           Ui::Pad(f.aircraftType, 6) + Ui::Pad(::FormatMoney(f.baseFareCents), 10) + validity +
                           (f.isActive ? "" : "  [inactive]"));
        }
        SetSelectedIndex(-1);
        Ui::Fill(m_items, rows);
        for (size_t i = 0; i < m_schedules.size(); ++i)
        {
            if (keepFlightId != 0 && m_schedules[i].flight.id == keepFlightId)
            {
                SelectedIndex(static_cast<int32_t>(i));
                Raise(L"SelectedIndex");
            }
        }
        if (!error.empty()) SetStatus(Ui::H(error));
    }

    void AdminFlightsViewModel::SelectedIndex(int32_t value)
    {
        if (value == m_selectedIndex) return;
        m_selectedIndex = value;
        if (value >= 0 && value < static_cast<int32_t>(m_schedules.size()))
            LoadForm(m_schedules[value].flight);
    }

    void AdminFlightsViewModel::LoadForm(Flight const& f)
    {
        auto indexOf = [](auto const& list, std::string const& code) {
            for (size_t i = 0; i < list.size(); ++i)
                if (list[i].code == code) return static_cast<int32_t>(i);
            return -1;
        };
        SetFormTitle(Ui::H("Edit " + f.flightNumber + " (#" + std::to_string(f.id) + ")"));
        SetFlightNumber(Ui::H(f.flightNumber));
        SetAirlineIndex(indexOf(m_airlines, f.airlineCode));
        SetFromIndex(indexOf(m_airports, f.fromAirport));
        SetToIndex(indexOf(m_airports, f.toAirport));
        SetAircraftIndex(indexOf(m_aircraftTypes, f.aircraftType));
        SetDepartureTime(Ui::H(TimeUtil::Format(f.departureMinutes)));
        SetDurationMinutes(Ui::H(std::to_string(f.durationMinutes)));
        SetBaseFare(Ui::H(PlainMoney(f.baseFareCents)));
        SetValidFrom(Ui::H(DateUtil::Format(f.validFrom)));
        SetValidTo(Ui::H(f.validTo ? DateUtil::Format(*f.validTo) : std::string()));
        SetMon(DaysOfWeek::Contains(f.daysOfWeek, 0));
        SetTue(DaysOfWeek::Contains(f.daysOfWeek, 1));
        SetWed(DaysOfWeek::Contains(f.daysOfWeek, 2));
        SetThu(DaysOfWeek::Contains(f.daysOfWeek, 3));
        SetFri(DaysOfWeek::Contains(f.daysOfWeek, 4));
        SetSat(DaysOfWeek::Contains(f.daysOfWeek, 5));
        SetSun(DaysOfWeek::Contains(f.daysOfWeek, 6));
        SetActive(f.isActive);
    }

    void AdminFlightsViewModel::Refresh()
    {
        int64_t keep = (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int32_t>(m_schedules.size()))
            ? m_schedules[m_selectedIndex].flight.id : 0;
        LoadList(keep);
        SetStatus(L"");
    }

    void AdminFlightsViewModel::NewFlight()
    {
        SetSelectedIndex(-1);
        SetFormTitle(L"New flight");
        SetFlightNumber(L"");
        SetAirlineIndex(m_airlines.empty() ? -1 : 0);
        SetFromIndex(m_airports.empty() ? -1 : 0);
        SetToIndex(m_airports.size() > 1 ? 1 : -1);
        SetAircraftIndex(m_aircraftTypes.empty() ? -1 : 0);
        SetDepartureTime(L"08:00");
        SetDurationMinutes(L"90");
        SetBaseFare(L"199.00");
        SetValidFrom(Ui::H(DateUtil::Format(AppHost::Get<IClock>()->TodayLocal())));
        SetValidTo(L"");
        SetMon(true); SetTue(true); SetWed(true); SetThu(true); SetFri(true); SetSat(true); SetSun(true);
        SetActive(true);
    }

    void AdminFlightsViewModel::SaveFlight()
    {
        bool editing = m_selectedIndex >= 0 && m_selectedIndex < static_cast<int32_t>(m_schedules.size());
        Flight f;
        if (editing) f = m_schedules[m_selectedIndex].flight;

        auto inRange = [](int32_t index, size_t size) { return index >= 0 && index < static_cast<int32_t>(size); };
        if (!inRange(m_airlineIndex, m_airlines.size())) { SetStatus(L"Choose an airline."); return; }
        if (!inRange(m_fromIndex, m_airports.size()) || !inRange(m_toIndex, m_airports.size()))
        {
            SetStatus(L"Choose the origin and destination airports.");
            return;
        }
        if (!inRange(m_aircraftIndex, m_aircraftTypes.size())) { SetStatus(L"Choose an aircraft type."); return; }
        auto departure = TimeUtil::Parse(Ui::Trim(Ui::S(m_departureTime)));
        if (!departure) { SetStatus(L"Departure time must be HH:MM (24-hour)."); return; }
        auto duration = ParseInt(Ui::S(m_durationMinutes));
        if (!duration) { SetStatus(L"Duration must be a whole number of minutes."); return; }
        auto fare = ParseMoney(Ui::S(m_baseFare));
        if (!fare) { SetStatus(L"Base fare must be an amount such as 199.00."); return; }
        auto validFrom = DateUtil::Parse(Ui::Trim(Ui::S(m_validFrom)));
        if (!validFrom) { SetStatus(L"Valid from must be a date (YYYY-MM-DD)."); return; }
        std::optional<int32_t> validTo;
        std::string validToText = Ui::Trim(Ui::S(m_validTo));
        if (!validToText.empty())
        {
            validTo = DateUtil::Parse(validToText);
            if (!validTo) { SetStatus(L"Valid to must be a date (YYYY-MM-DD) or empty."); return; }
        }

        uint8_t days = 0;
        bool flags[] = { m_mon, m_tue, m_wed, m_thu, m_fri, m_sat, m_sun };
        for (int i = 0; i < 7; ++i)
            if (flags[i]) days = static_cast<uint8_t>(days | (1 << i));

        f.flightNumber = Ui::S(m_flightNumber);
        f.airlineCode = m_airlines[m_airlineIndex].code;
        f.fromAirport = m_airports[m_fromIndex].code;
        f.toAirport = m_airports[m_toIndex].code;
        f.aircraftType = m_aircraftTypes[m_aircraftIndex].code;
        f.departureMinutes = *departure;
        f.durationMinutes = *duration;
        f.baseFareCents = *fare;
        f.validFrom = *validFrom;
        f.validTo = validTo;
        f.daysOfWeek = days;
        f.isActive = m_active;

        Flight saved;
        auto error = Ui::Try([&] {
            auto admin = AppHost::Get<FlightManagementService>();
            saved = editing ? admin->UpdateFlight(f) : admin->AddFlight(f);
        });
        if (!error.empty())
        {
            SetStatus(Ui::H(error));
            return;
        }
        LoadList(saved.id);
        SetStatus(Ui::H("Flight " + saved.flightNumber + (editing ? " updated." : " added.")));
    }

    void AdminFlightsViewModel::RemoveFlight()
    {
        if (m_selectedIndex < 0 || m_selectedIndex >= static_cast<int32_t>(m_schedules.size()))
        {
            SetStatus(L"Select a flight first.");
            return;
        }
        auto f = m_schedules[m_selectedIndex].flight;
        FlightManagementService::RemoveResult result{};
        auto error = Ui::Try([&] { result = AppHost::Get<FlightManagementService>()->RemoveFlight(f.id); });
        if (!error.empty())
        {
            SetStatus(Ui::H(error));
            return;
        }
        NewFlight();
        LoadList(0);
        SetStatus(Ui::H(result == FlightManagementService::RemoveResult::Deleted
            ? "Flight " + f.flightNumber + " deleted."
            : "Flight " + f.flightNumber + " has booking history, so it was deactivated instead of deleted."));
    }

    void AdminFlightsViewModel::CancelOnDate()
    {
        if (m_selectedIndex < 0 || m_selectedIndex >= static_cast<int32_t>(m_schedules.size()))
        {
            SetStatus(L"Select a flight first.");
            return;
        }
        auto date = DateUtil::Parse(Ui::Trim(Ui::S(m_cancelDate)));
        if (!date) { SetStatus(L"Enter the date to cancel as YYYY-MM-DD."); return; }
        auto f = m_schedules[m_selectedIndex].flight;
        int cancelled = 0;
        auto error = Ui::Try([&] { cancelled = AppHost::Get<FlightManagementService>()->CancelFlightOnDate(f.id, *date); });
        if (!error.empty())
        {
            SetStatus(Ui::H(error));
            return;
        }
        SetStatus(Ui::H(f.flightNumber + " on " + DateUtil::Format(*date) + " cancelled. " + std::to_string(cancelled) +
                        " seat(s) were cancelled and refunded."));
    }
}

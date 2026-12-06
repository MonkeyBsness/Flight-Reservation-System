#include "pch.h"
#include "AgentScheduleViewModel.h"
#if __has_include("AgentScheduleViewModel.g.cpp")
#include "AgentScheduleViewModel.g.cpp"
#endif

#include "../Common/Clock.h"
#include "../Services/Headers/BookingService.h"
#include "../Services/Headers/FlightService.h"

namespace winrt::Flight_Reservation_System::implementation
{
    AgentScheduleViewModel::AgentScheduleViewModel()
    {
        m_date = Ui::ToDateRef(AppHost::Get<IClock>()->TodayLocal());

        std::vector<FlightScheduleView> schedules;
        auto error = Ui::Try([&] { schedules = AppHost::Get<FlightService>()->GetSchedules(); });
        std::vector<std::string> rows;
        for (auto const& s : schedules)
        {
            auto const& f = s.flight;
            rows.push_back(Ui::Pad(f.flightNumber, 8) + Ui::Pad(s.airline.name, 16) +
                           Ui::Pad(f.fromAirport + "->" + f.toAirport, 9) + Ui::Pad(TimeUtil::Format(f.departureMinutes), 7) +
                           Ui::Pad(TimeUtil::FormatDuration(f.durationMinutes), 9) + Ui::Pad(s.daysText, 22) +
                           Ui::Pad(f.aircraftType, 6) + (f.isActive ? "" : "[inactive]"));
        }
        Ui::Fill(m_timetable, rows);
        if (!error.empty()) m_status = Ui::H(error);

        Load();
    }

    void AgentScheduleViewModel::Load()
    {
        int32_t date = Ui::FromDateRef(m_date);
        if (!date) date = AppHost::Get<IClock>()->TodayLocal();
        std::string airport = Ui::Trim(Ui::S(m_airportFilter));

        std::vector<FlightOffer> list;
        auto error = Ui::Try([&] {
            std::optional<std::string> filter;
            if (!airport.empty()) filter = airport;
            list = AppHost::Get<FlightService>()->GetDepartures(date, filter);
        });
        m_departureOffers = list;
        m_loadedDate = date;

        std::vector<std::string> rows;
        for (auto const& o : m_departureOffers)
        {
            std::string row = Ui::Pad(TimeUtil::Format(o.departureMinutes), 7) + Ui::Pad(o.flightNumber, 8) +
                              Ui::Pad(o.from.code + "->" + o.to.code, 9) + Ui::Pad(o.aircraftCode, 6);
            for (auto const& c : o.cabins)
                row += Ui::Pad(::ToString(c.seatClass) + " " + std::to_string(c.totalSeats - c.availableSeats) + "/" +
                               std::to_string(c.totalSeats), 22);
            if (o.isCancelled) row += "CANCELLED";
            rows.push_back(row);
        }
        SetSelectedIndex(-1);
        Ui::Fill(m_manifest, {});
        Ui::Fill(m_departures, rows);

        if (!error.empty()) SetStatus(Ui::H(error));
        else SetStatus(Ui::H(std::to_string(rows.size()) + " departure(s) on " + Ui::LongDate(date) +
                             ". Numbers show booked/total seats. Select a flight to see its passengers."));
    }

    void AgentScheduleViewModel::SelectedIndex(int32_t value)
    {
        if (value == m_selectedIndex) return;
        m_selectedIndex = value;
        Ui::Fill(m_manifest, {});
        if (value < 0 || value >= static_cast<int32_t>(m_departureOffers.size())) return;

        PassengerManifest manifest;
        auto const& offer = m_departureOffers[value];
        auto error = Ui::Try([&] {
            manifest = AppHost::Get<BookingService>()->GetPassengerManifest(offer.flightId, m_loadedDate);
        });
        std::vector<std::string> rows;
        for (auto const& p : manifest.passengers)
            rows.push_back(Ui::Pad(p.seatLabel, 5) + Ui::Pad(::ToString(p.seatClass), 17) +
                           Ui::Pad(p.passenger.FullName(), 24) + Ui::Pad(p.confirmationCode, 8) + ::ToString(p.status));
        if (!error.empty()) rows.push_back(error);
        else if (rows.empty()) rows.push_back("No passengers booked on " + offer.flightNumber + ".");
        Ui::Fill(m_manifest, rows);
    }
}

#include "pch.h"
#include "AgentBookingsViewModel.h"
#if __has_include("AgentBookingsViewModel.g.cpp")
#include "AgentBookingsViewModel.g.cpp"
#endif

#include "../Services/Headers/BookingService.h"
#include "../Services/Headers/FlightService.h"

#include <cctype>

namespace winrt::Flight_Reservation_System::implementation
{
    AgentBookingsViewModel::AgentBookingsViewModel()
    {
        RunSearch(0);
    }

    void AgentBookingsViewModel::RunSearch(int64_t keepBookingId)
    {
        std::vector<BookingSummary> list;
        auto error = Ui::Try([&] { list = AppHost::Get<BookingService>()->SearchBookings(Ui::S(m_query)); });
        m_found = list;

        std::vector<std::string> rows;
        for (auto const& b : m_found)
        {
            rows.push_back(Ui::Pad(b.confirmationCode, 8) + Ui::Pad(::ToString(b.status), 16) +
                           Ui::Pad(b.flight.flightNumber, 8) + Ui::Pad(b.flight.from.code + "->" + b.flight.to.code, 9) +
                           Ui::Pad(DateUtil::Format(b.flight.departureDate), 12) +
                           Ui::Pad(::FormatMoney(b.totalCents), 11) + b.passengerNames);
        }

        SetSelectedIndex(-1);
        ClearDetail();
        Ui::Fill(m_results, rows);

        for (size_t i = 0; i < m_found.size(); ++i)
        {
            if (keepBookingId != 0 && m_found[i].bookingId == keepBookingId)
            {
                SelectedIndex(static_cast<int32_t>(i));
                Raise(L"SelectedIndex");
            }
        }
        if (!error.empty()) SetStatus(Ui::H(error));
        else SetStatus(Ui::H(std::to_string(m_found.size()) + " booking(s) found."));
    }

    void AgentBookingsViewModel::ClearDetail()
    {
        m_details.reset();
        m_reservationIds.clear();
        m_alternativeOffers.clear();
        SetDetail(L"");
        SetPassengerIndex(-1);
        Ui::Fill(m_passengerOptions, {});
        SetAlternativeIndex(-1);
        Ui::Fill(m_alternatives, {});
        SetNewSeat(L"");
    }

    void AgentBookingsViewModel::LoadDetail(int64_t bookingId)
    {
        BookingDetails d;
        auto error = Ui::Try([&] { d = AppHost::Get<BookingService>()->GetBooking(bookingId); });
        ClearDetail();
        if (!error.empty())
        {
            SetStatus(Ui::H(error));
            return;
        }
        m_details = d;

        auto const& f = d.flight;
        std::string text = "Booking " + d.booking.confirmationCode + "  (" + ::ToString(d.booking.status) + ")\n" +
                           "Booked by: " + d.bookedByUsername + " on " + TimeUtil::FormatTimestamp(d.booking.createdAt) + "\n" +
                           "Flight: " + f.flightNumber + " " + f.airline.name + "  " + f.from.code + " -> " + f.to.code + "\n" +
                           "Date: " + Ui::LongDate(f.departureDate) + "  " + Ui::FlightTimes(f) +
                           (f.isCancelled ? "  [FLIGHT CANCELLED]" : "") + "\n\nPassengers:\n";
        std::vector<std::string> options;
        for (auto const& r : d.reservations)
        {
            text += "  " + Ui::Pad(r.passenger.FullName(), 22) + Ui::Pad(r.seatLabel, 5) +
                    Ui::Pad(::ToString(r.reservation.seatClass), 17) + Ui::Pad(::FormatMoney(r.reservation.priceCents), 11) +
                    ::ToString(r.reservation.status) + "\n";
            if (::IsActive(r.reservation.status))
            {
                m_reservationIds.push_back(r.reservation.id);
                options.push_back(r.passenger.FullName() + " - seat " + r.seatLabel);
            }
        }
        text += "\nPayments:\n";
        if (d.payments.empty()) text += "  (none)\n";
        for (auto const& p : d.payments)
        {
            text += "  " + TimeUtil::FormatTimestamp(p.createdAt) + "  " + Ui::Pad(::ToString(p.type), 7) +
                    Ui::Pad(::FormatMoney(p.amountCents), 11) + Ui::Pad(::ToString(p.status), 10) +
                    (p.cardLast4.empty() ? "" : "card ending " + p.cardLast4) + "\n";
        }
        text += "\nTotal " + ::FormatMoney(d.totalCents) + "   Paid " + ::FormatMoney(d.paidCents);
        if (d.balanceDueCents > 0) text += "   Due " + ::FormatMoney(d.balanceDueCents);
        SetDetail(Ui::H(text));

        Ui::Fill(m_passengerOptions, options);
        if (!options.empty()) SetPassengerIndex(0);
        SetNewDate(Ui::ToDateRef(f.departureDate));
    }

    void AgentBookingsViewModel::SelectedIndex(int32_t value)
    {
        if (value == m_selectedIndex) return;
        m_selectedIndex = value;
        if (value >= 0 && value < static_cast<int32_t>(m_found.size()))
            LoadDetail(m_found[value].bookingId);
        else
            ClearDetail();
    }

    void AgentBookingsViewModel::Search()
    {
        RunSearch(0);
    }

    void AgentBookingsViewModel::CancelBooking()
    {
        if (!m_details) { SetStatus(L"Select a booking first."); return; }
        int64_t id = m_details->booking.id;
        auto error = Ui::Try([&] { AppHost::Get<BookingService>()->CancelBooking(id); });
        RunSearch(id);
        SetStatus(Ui::H(error.empty() ? "Booking cancelled. Any payment was refunded to the original card." : error));
    }

    void AgentBookingsViewModel::CancelPassenger()
    {
        if (!m_details) { SetStatus(L"Select a booking first."); return; }
        if (m_passengerIndex < 0 || m_passengerIndex >= static_cast<int32_t>(m_reservationIds.size()))
        {
            SetStatus(L"Select a passenger first.");
            return;
        }
        int64_t bookingId = m_details->booking.id;
        int64_t reservationId = m_reservationIds[m_passengerIndex];
        auto error = Ui::Try([&] { AppHost::Get<BookingService>()->CancelReservation(reservationId); });
        RunSearch(bookingId);
        SetStatus(Ui::H(error.empty() ? "Passenger removed from the booking; their fare was refunded." : error));
    }

    void AgentBookingsViewModel::ChangeSeat()
    {
        if (!m_details) { SetStatus(L"Select a booking first."); return; }
        if (m_passengerIndex < 0 || m_passengerIndex >= static_cast<int32_t>(m_reservationIds.size()))
        {
            SetStatus(L"Select a passenger first.");
            return;
        }
        int64_t bookingId = m_details->booking.id;
        int64_t reservationId = m_reservationIds[m_passengerIndex];
        std::string label = Ui::Trim(Ui::S(m_newSeat));
        for (auto& c : label) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));

        auto error = Ui::Try([&] {
            auto map = AppHost::Get<FlightService>()->GetSeatMap(m_details->flight.flightId, m_details->flight.departureDate);
            int seatIndex = -1;
            for (auto const& row : map.rows)
                for (auto const& seat : row.seats)
                    if (seat.label == label) seatIndex = seat.index;
            if (seatIndex < 0) throw ValidationError("Seat \"" + label + "\" does not exist on this aircraft.");
            AppHost::Get<BookingService>()->ChangeSeat(reservationId, seatIndex);
        });
        RunSearch(bookingId);
        SetStatus(Ui::H(error.empty() ? "Seat changed to " + label + "." : error));
    }

    void AgentBookingsViewModel::FindFlights()
    {
        if (!m_details) { SetStatus(L"Select a booking first."); return; }
        int32_t date = Ui::FromDateRef(m_newDate);
        if (!date) { SetStatus(L"Choose a date first."); return; }

        auto const& d = *m_details;
        int passengers = 0;
        std::optional<SeatClass> seatClass;
        for (auto const& r : d.reservations)
        {
            if (!::IsActive(r.reservation.status)) continue;
            ++passengers;
            seatClass = r.reservation.seatClass;
        }
        if (passengers == 0) { SetStatus(L"This booking has no active passengers."); return; }

        FlightSearchCriteria criteria;
        criteria.fromAirport = d.flight.from.code;
        criteria.toAirport = d.flight.to.code;
        criteria.date = date;
        criteria.passengers = passengers;
        criteria.seatClass = seatClass;

        std::vector<FlightOffer> offers;
        auto error = Ui::Try([&] { offers = AppHost::Get<FlightService>()->SearchFlights(criteria); });
        m_alternativeOffers.clear();
        std::vector<std::string> rows;
        for (auto const& o : offers)
        {
            if (o.flightId == d.flight.flightId && o.departureDate == d.flight.departureDate) continue;
            auto cabin = seatClass ? o.Cabin(*seatClass) : nullptr;
            m_alternativeOffers.push_back(o);
            rows.push_back(o.flightNumber + "  " + Ui::FlightTimes(o) +
                           (cabin ? "  " + ::ToString(cabin->seatClass) + " " + ::FormatMoney(cabin->fareCents) +
                                    " (" + std::to_string(cabin->availableSeats) + " left)" : std::string()));
        }
        SetAlternativeIndex(-1);
        Ui::Fill(m_alternatives, rows);
        if (!rows.empty()) SetAlternativeIndex(0);

        if (!error.empty()) SetStatus(Ui::H(error));
        else if (rows.empty()) SetStatus(L"No other flights with enough seats on that date.");
        else SetStatus(Ui::H(std::to_string(rows.size()) + " alternative flight(s). Pick one and click \"Move booking\"."));
    }

    void AgentBookingsViewModel::ChangeFlight()
    {
        if (!m_details) { SetStatus(L"Select a booking first."); return; }
        if (m_alternativeIndex < 0 || m_alternativeIndex >= static_cast<int32_t>(m_alternativeOffers.size()))
        {
            SetStatus(L"Find and choose a new flight first.");
            return;
        }
        int64_t bookingId = m_details->booking.id;
        auto const target = m_alternativeOffers[m_alternativeIndex];
        int64_t oldTotal = m_details->totalCents;

        BookingDetails updated;
        auto error = Ui::Try([&] {
            updated = AppHost::Get<BookingService>()->ChangeFlight(bookingId, target.flightId, target.departureDate);
        });
        RunSearch(bookingId);
        if (!error.empty())
        {
            SetStatus(Ui::H(error));
            return;
        }
        std::string message = "Booking moved to " + target.flightNumber + " on " + DateUtil::Format(target.departureDate) +
                              ". New total " + ::FormatMoney(updated.totalCents);
        if (updated.totalCents > oldTotal) message += " (fare difference charged to the original card).";
        else if (updated.totalCents < oldTotal) message += " (fare difference refunded to the original card).";
        else message += ".";
        SetStatus(Ui::H(message));
    }
}

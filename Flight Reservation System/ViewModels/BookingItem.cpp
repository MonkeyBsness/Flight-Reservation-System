#include "pch.h"
#include "BookingItem.h"
#if __has_include("BookingItem.g.cpp")
#include "BookingItem.g.cpp"
#endif

#include "../Services/Headers/BookingService.h"
#include "../Services/Headers/SupportService.h"

namespace winrt::Flight_Reservation_System::implementation
{
    BookingItem::BookingItem() = default;

    void BookingItem::Init(BookingDetails const& d)
    {
        m_bookingId = d.booking.id;
        auto const& f = d.flight;

        SetHeader(Ui::H("Booking " + d.booking.confirmationCode + "  ·  " + ::ToString(d.booking.status)));
        SetFlightLine(Ui::H(f.flightNumber + " " + f.airline.name + "  ·  " + Ui::AirportLabel(f.from) +
                            " → " + Ui::AirportLabel(f.to)));

        std::string time = Ui::LongDate(f.departureDate) + "  ·  " + Ui::FlightTimes(f);
        if (f.isCancelled) time += "  ·  This flight was cancelled by the airline";
        SetTimeLine(Ui::H(time));

        std::string passengers;
        for (auto const& r : d.reservations)
        {
            if (!passengers.empty()) passengers += ", ";
            passengers += r.passenger.FullName();
            if (::IsActive(r.reservation.status))
                passengers += " (seat " + r.seatLabel + ", " + ::ToString(r.reservation.seatClass) + ")";
            else
                passengers += " (" + ::ToString(r.reservation.status) + ")";
        }
        SetPassengerLine(Ui::H("Passengers: " + passengers));

        std::string total = "Total " + ::FormatMoney(d.totalCents) + "  ·  Paid " + ::FormatMoney(d.paidCents);
        if (d.balanceDueCents > 0) total += "  ·  Due " + ::FormatMoney(d.balanceDueCents);
        SetTotalLine(Ui::H(total));

        SetActionsVisibility(Ui::Vis(d.canCancel));
        SetConfirmVisibility(Ui::Visibility::Collapsed);
        if (d.booking.status == BookingStatus::PendingPayment)
            SetMessage(L"Payment was not completed. Unpaid seats are released 15 minutes after booking.");
        else
            SetMessage(L"");
    }

    void BookingItem::Cancel()
    {
        SetActionsVisibility(Ui::Visibility::Collapsed);
        SetConfirmVisibility(Ui::Visibility::Visible);
        SetMessage(L"Cancel this booking? Any amount paid will be refunded to the original card.");
    }

    void BookingItem::KeepBooking()
    {
        SetConfirmVisibility(Ui::Visibility::Collapsed);
        SetActionsVisibility(Ui::Visibility::Visible);
        SetMessage(L"");
    }

    void BookingItem::ConfirmCancel()
    {
        BookingDetails details;
        auto error = Ui::Try([&] { details = AppHost::Get<BookingService>()->CancelBooking(m_bookingId); });
        if (!error.empty())
        {
            KeepBooking();
            SetMessage(Ui::H(error));
            return;
        }
        Init(details);
        SetMessage(L"Booking cancelled. Any payment has been refunded to the original card.");
    }

    void BookingItem::RequestChange()
    {
        auto error = Ui::Try([&] { AppHost::Get<SupportService>()->RequestBookingChange(m_bookingId); });
        if (error.empty())
            SetMessage(L"An agent has been notified and will reply under Customer service to arrange the change.");
        else
            SetMessage(Ui::H(error));
    }
}

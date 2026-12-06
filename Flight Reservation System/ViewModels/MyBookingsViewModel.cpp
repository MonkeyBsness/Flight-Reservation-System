#include "pch.h"
#include "MyBookingsViewModel.h"
#if __has_include("MyBookingsViewModel.g.cpp")
#include "MyBookingsViewModel.g.cpp"
#endif

#include "BookingItem.h"
#include "../Services/Headers/BookingService.h"

namespace winrt::Flight_Reservation_System::implementation
{
    MyBookingsViewModel::MyBookingsViewModel()
    {
        Refresh();
    }

    void MyBookingsViewModel::Refresh()
    {
        std::vector<BookingDetails> list;
        auto error = Ui::Try([&] {
            auto service = AppHost::Get<BookingService>();
            for (auto const& summary : service->GetMyBookings())
                list.push_back(service->GetBooking(summary.bookingId));
        });

        m_bookings.Clear();
        for (auto const& details : list)
        {
            auto item = winrt::make<implementation::BookingItem>();
            winrt::get_self<implementation::BookingItem>(item)->Init(details);
            m_bookings.Append(item);
        }

        if (!error.empty())
            SetMessage(Ui::H(error));
        else if (list.empty())
            SetMessage(L"You have no bookings yet.");
        else
            SetMessage(Ui::H(std::to_string(list.size()) + " booking(s). To change a booking, use \"Request a change\" "
                             "and an agent will contact you."));
    }
}

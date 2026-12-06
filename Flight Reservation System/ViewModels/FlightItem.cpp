#include "pch.h"
#include "FlightItem.h"
#if __has_include("FlightItem.g.cpp")
#include "FlightItem.g.cpp"
#endif

namespace winrt::Flight_Reservation_System::implementation
{
    FlightItem::FlightItem() = default;

    void FlightItem::Init(FlightOffer const& offer, int passengers, std::function<void(SeatClass)> onSelect)
    {
        m_onSelect = std::move(onSelect);
        SetTimes(Ui::H(Ui::FlightTimes(offer)));
        SetFlightLine(Ui::H(offer.flightNumber + "  ·  " + offer.airline.name));
        SetRouteLine(Ui::H(offer.from.code + " → " + offer.to.code + "  ·  " +
                           TimeUtil::FormatDuration(offer.durationMinutes) + "  ·  " + offer.aircraftName));

        for (auto const& cabin : offer.cabins)
        {
            bool enough = cabin.availableSeats >= passengers;
            auto text = Ui::H(::ToString(cabin.seatClass) + "  " + ::FormatMoney(cabin.fareCents) + "\n" +
                              std::to_string(cabin.availableSeats) + " seats left");
            switch (cabin.seatClass)
            {
            case SeatClass::Economy:        SetEconomyText(text);  SetEconomyVisibility(Ui::Vis(enough)); break;
            case SeatClass::PremiumEconomy: SetPremiumText(text);  SetPremiumVisibility(Ui::Vis(enough)); break;
            case SeatClass::Business:       SetBusinessText(text); SetBusinessVisibility(Ui::Vis(enough)); break;
            case SeatClass::First:          SetFirstText(text);    SetFirstVisibility(Ui::Vis(enough)); break;
            }
        }
    }

    void FlightItem::SelectEconomy()  { if (m_onSelect) m_onSelect(SeatClass::Economy); }
    void FlightItem::SelectPremium()  { if (m_onSelect) m_onSelect(SeatClass::PremiumEconomy); }
    void FlightItem::SelectBusiness() { if (m_onSelect) m_onSelect(SeatClass::Business); }
    void FlightItem::SelectFirst()    { if (m_onSelect) m_onSelect(SeatClass::First); }
}

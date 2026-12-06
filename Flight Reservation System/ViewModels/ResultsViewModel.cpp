#include "pch.h"
#include "ResultsViewModel.h"
#if __has_include("ResultsViewModel.g.cpp")
#include "ResultsViewModel.g.cpp"
#endif

#include "AppState.h"
#include "FlightItem.h"
#include "NavigationService.h"
#include "../Services/Headers/FlightService.h"

#include <algorithm>
#include <cstdint>

namespace
{
    bool DepartsAfter(FlightSummary const& candidate, FlightSummary const& outbound)
    {
        int64_t arrive = DateUtil::ToDays(outbound.arrivalDate) * TimeUtil::MinutesPerDay + outbound.arrivalMinutes;
        int64_t depart = DateUtil::ToDays(candidate.departureDate) * TimeUtil::MinutesPerDay + candidate.departureMinutes;
        return depart >= arrive + 60;
    }
}

namespace winrt::Flight_Reservation_System::implementation
{
    ResultsViewModel::ResultsViewModel()
    {
        auto const& state = AppState::Get();
        if (!state.hasSearch)
        {
            m_message = Ui::H("Search for flights above to see results.");
            return;
        }

        m_leg = (state.roundTrip && state.resultsLeg == 1 && state.outbound) ? 1 : 0;
        m_passengers = state.passengers;
        std::string from = m_leg == 0 ? state.fromCode : state.toCode;
        std::string to = m_leg == 0 ? state.toCode : state.fromCode;
        int32_t date = m_leg == 0 ? state.departDate : state.returnDate;

        if (m_leg == 0)
            m_heading = Ui::H(state.roundTrip ? "Select your departing flight (1 of 2)" : "Select your flight");
        else
            m_heading = Ui::H("Select your return flight (2 of 2)");

        FlightSearchCriteria criteria;
        criteria.fromAirport = from;
        criteria.toAirport = to;
        criteria.date = date;
        criteria.passengers = state.passengers;
        if (!state.airlineCode.empty()) criteria.airlineCode = state.airlineCode;

        std::string fromLabel = from, toLabel = to;
        auto error = Ui::Try([&] {
            auto flights = AppHost::Get<FlightService>();
            for (auto const& a : flights->GetAirports())
            {
                if (a.code == from) fromLabel = Ui::AirportLabel(a);
                if (a.code == to) toLabel = Ui::AirportLabel(a);
            }
            m_offers = flights->SearchFlights(criteria);
        });

        std::string sub = fromLabel + " → " + toLabel + "  ·  " + Ui::LongDate(date) + "  ·  " +
                          Ui::Passengers(state.passengers);
        if (!state.airlineCode.empty()) sub += "  ·  " + state.airlineCode + " flights only";
        m_subHeading = Ui::H(sub);

        if (m_leg == 1)
        {
            auto const& out = *state.outbound;
            m_outboundSummary = Ui::H("Departing flight: " + out.offer.flightNumber + "  ·  " +
                                      Ui::LongDate(out.offer.departureDate) + "  " + Ui::FlightTimes(out.offer) +
                                      "  ·  " + ::ToString(out.seatClass) + "  ·  " +
                                      ::FormatMoney(out.fareCents) + " per person");
            m_outboundVisibility = Ui::Visibility::Visible;
            m_offers.erase(std::remove_if(m_offers.begin(), m_offers.end(),
                                          [&](FlightOffer const& o) { return !DepartsAfter(o, out.offer); }),
                           m_offers.end());
        }

        if (!error.empty())
            m_message = Ui::H(error);
        else if (m_offers.empty())
            m_message = Ui::H(m_leg == 0
                ? "No flights found for this date. Try another date or airline."
                : "No return flights found for this date. Try another return date.");
        else
            m_message = Ui::H(std::to_string(m_offers.size()) + " flight(s) found. Choose a fare to continue.");

        Rebuild();
    }

    void ResultsViewModel::SortIndex(int32_t value)
    {
        if (value < 0 || value == m_sortIndex) return;
        m_sortIndex = value;
        Rebuild();
    }

    void ResultsViewModel::Rebuild()
    {
        int passengers = m_passengers;
        auto lowestFare = [passengers](FlightOffer const& o) {
            int64_t best = INT64_MAX;
            for (auto const& c : o.cabins)
                if (c.availableSeats >= passengers && c.fareCents < best) best = c.fareCents;
            return best;
        };

        auto sorted = m_offers;
        switch (m_sortIndex)
        {
        case 1:
            std::stable_sort(sorted.begin(), sorted.end(), [](FlightOffer const& a, FlightOffer const& b) {
                return a.departureMinutes > b.departureMinutes; });
            break;
        case 2:
            std::stable_sort(sorted.begin(), sorted.end(), [&](FlightOffer const& a, FlightOffer const& b) {
                return lowestFare(a) < lowestFare(b); });
            break;
        case 3:
            std::stable_sort(sorted.begin(), sorted.end(), [&](FlightOffer const& a, FlightOffer const& b) {
                return lowestFare(a) > lowestFare(b); });
            break;
        default:
            std::stable_sort(sorted.begin(), sorted.end(), [](FlightOffer const& a, FlightOffer const& b) {
                return a.departureMinutes < b.departureMinutes; });
            break;
        }

        m_flights.Clear();
        for (auto const& offer : sorted)
        {
            auto item = winrt::make<implementation::FlightItem>();
            int64_t flightId = offer.flightId;
            winrt::get_self<implementation::FlightItem>(item)->Init(offer, m_passengers,
                [this, flightId](SeatClass seatClass) { Select(flightId, seatClass); });
            m_flights.Append(item);
        }
    }

    void ResultsViewModel::Select(int64_t flightId, SeatClass seatClass)
    {
        auto keepAlive = get_strong();
        auto it = std::find_if(m_offers.begin(), m_offers.end(),
                               [flightId](FlightOffer const& o) { return o.flightId == flightId; });
        if (it == m_offers.end()) return;
        auto cabin = it->Cabin(seatClass);
        if (!cabin) return;

        SelectedFlight selected{ *it, seatClass, cabin->fareCents };
        auto& state = AppState::Get();
        if (m_leg == 0)
        {
            state.outbound = selected;
            state.inbound.reset();
            if (state.roundTrip)
            {
                state.resultsLeg = 1;
                NavigationService::Navigate(AppPage::Results);
            }
            else
            {
                NavigationService::GoToCheckout();
            }
        }
        else
        {
            state.inbound = selected;
            NavigationService::GoToCheckout();
        }
    }

    void ResultsViewModel::ChangeOutbound()
    {
        AppState::Get().resultsLeg = 0;
        NavigationService::Navigate(AppPage::Results);
    }
}

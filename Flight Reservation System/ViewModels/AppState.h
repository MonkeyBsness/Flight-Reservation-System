#pragma once

#include "../Services/Headers/Dto.h"

#include <optional>
#include <string>

struct SelectedFlight
{
    FlightOffer offer;
    SeatClass   seatClass = SeatClass::Economy;
    int64_t     fareCents = 0;
};

// Shared in-memory UI state passed across pages during a search and checkout flow.
class AppState
{
public:
    static AppState& Get()
    {
        static AppState instance;
        return instance;
    }

    bool        hasSearch = false;
    bool        roundTrip = false;
    std::string fromCode;
    std::string toCode;
    int32_t     departDate = 0;
    int32_t     returnDate = 0;
    int         passengers = 1;
    std::string airlineCode;

    int                           resultsLeg = 0;
    std::optional<SelectedFlight> outbound;
    std::optional<SelectedFlight> inbound;

    bool continueToCheckout = false;

    std::string confirmationText;

    void ClearSelection()
    {
        resultsLeg = 0;
        outbound.reset();
        inbound.reset();
        continueToCheckout = false;
    }

private:
    AppState() = default;
};

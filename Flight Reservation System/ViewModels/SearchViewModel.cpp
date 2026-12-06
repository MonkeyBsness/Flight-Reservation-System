#include "pch.h"
#include "SearchViewModel.h"
#if __has_include("SearchViewModel.g.cpp")
#include "SearchViewModel.g.cpp"
#endif

#include "AppState.h"
#include "NavigationService.h"
#include "../Common/Clock.h"
#include "../Services/Headers/FlightService.h"

#include <algorithm>
#include <cctype>

namespace
{
    const char* const kPopularCodes[] = { "YYC", "YVR", "YYZ", "YUL", "LHR" };

    bool Contains(std::string const& haystack, std::string const& needle)
    {
        return Ui::Lower(haystack).find(needle) != std::string::npos;
    }
}

namespace winrt::Flight_Reservation_System::implementation
{
    SearchViewModel::SearchViewModel()
    {
        int32_t today = AppHost::Get<IClock>()->TodayLocal();
        auto error = Ui::Try([&] {
            auto flights = AppHost::Get<FlightService>();
            m_airports = flights->GetAirports();
            m_airlines = flights->GetAirlines();
        });

        m_minDate = Ui::ToDateTime(today);
        m_maxDate = Ui::ToDateTime(DateUtil::AddDays(today, 365));

        m_airlineOptions.Append(Ui::Box("Any airline"));
        for (auto const& a : m_airlines) m_airlineOptions.Append(Ui::Box(a.name + " (" + a.code + ")"));

        auto const& state = AppState::Get();
        if (state.hasSearch)
        {
            m_tripType = state.roundTrip ? 1 : 0;
            m_originCode = state.fromCode;
            m_destinationCode = state.toCode;
            if (auto a = FindAirport(m_originCode)) m_originText = Ui::H(Ui::AirportLabel(*a));
            if (auto a = FindAirport(m_destinationCode)) m_destinationText = Ui::H(Ui::AirportLabel(*a));
            m_departDate = Ui::ToDateRef(state.departDate >= today ? state.departDate : today);
            if (state.roundTrip && state.returnDate >= today) m_returnDate = Ui::ToDateRef(state.returnDate);
            m_passengerIndex = std::clamp(state.passengers, 1, kMaxPassengersPerBooking) - 1;
            for (size_t i = 0; i < m_airlines.size(); ++i)
                if (m_airlines[i].code == state.airlineCode) m_airlineIndex = static_cast<int32_t>(i + 1);
        }
        else
        {
            m_departDate = Ui::ToDateRef(DateUtil::AddDays(today, 1));
        }
        m_returnVisibility = Ui::Vis(m_tripType == 1);
        if (!error.empty()) m_errorMessage = Ui::H(error);
    }

    void SearchViewModel::TripType(int32_t value)
    {
        if (value < 0) return;
        m_tripType = value;
        SetReturnVisibility(Ui::Vis(value == 1));
        if (value == 1 && !m_returnDate)
        {
            int32_t depart = Ui::FromDateRef(m_departDate);
            if (depart) SetReturnDate(Ui::ToDateRef(DateUtil::AddDays(depart, 7)));
        }
    }

    Airport const* SearchViewModel::FindAirport(std::string const& code) const
    {
        for (auto const& a : m_airports)
            if (a.code == code) return &a;
        return nullptr;
    }

    std::optional<std::string> SearchViewModel::Resolve(std::string const& text, std::vector<Airport> const& source) const
    {
        std::string t = Ui::Trim(text);
        if (t.empty()) return std::nullopt;
        if (auto code = Ui::ParseAirportCode(t))
        {
            for (auto const& a : source)
                if (a.code == *code) return code;
            return std::nullopt;
        }
        std::optional<std::string> found;
        int matches = 0;
        for (auto const& a : source)
        {
            if (Ui::Lower(a.city) == Ui::Lower(t))
            {
                found = a.code;
                ++matches;
            }
        }
        return matches == 1 ? found : std::nullopt;
    }

    std::vector<Airport> SearchViewModel::DestinationsFor(std::string const& originCode) const
    {
        if (originCode.empty()) return m_airports;
        std::vector<Airport> result;
        Ui::Try([&] { result = AppHost::Get<FlightService>()->GetReachableDestinations(originCode); });
        return result;
    }

    std::vector<std::string> SearchViewModel::BuildOptions(std::vector<Airport> const& source, std::string const& filter) const
    {
        auto sorted = source;
        std::sort(sorted.begin(), sorted.end(), [](Airport const& a, Airport const& b) {
            return a.city != b.city ? a.city < b.city : a.code < b.code;
        });

        std::vector<std::string> options;
        std::string f = Ui::Lower(Ui::Trim(filter));
        if (!f.empty())
        {
            for (auto const& a : sorted)
                if (Contains(a.code, f) || Contains(a.city, f) || Contains(a.name, f))
                    options.push_back(Ui::AirportOption(a));
            return options;
        }

        std::vector<std::string> popular;
        for (auto const* code : kPopularCodes)
            for (auto const& a : sorted)
                if (a.code == code) popular.push_back(Ui::AirportOption(a));
        if (!popular.empty())
        {
            options.push_back("— Popular —");
            options.insert(options.end(), popular.begin(), popular.end());
        }
        char letter = 0;
        for (auto const& a : sorted)
        {
            char first = a.city.empty() ? '?' : static_cast<char>(std::toupper(static_cast<unsigned char>(a.city[0])));
            if (first != letter)
            {
                letter = first;
                options.push_back(std::string("— ") + letter + " —");
            }
            options.push_back(Ui::AirportOption(a));
        }
        return options;
    }

    void SearchViewModel::RefreshOriginSuggestions(winrt::hstring const& text)
    {
        Ui::Fill(m_originSuggestions, BuildOptions(m_airports, Ui::S(text)));
    }

    void SearchViewModel::RefreshDestinationSuggestions(winrt::hstring const& text)
    {
        auto origin = Resolve(Ui::S(m_originText), m_airports).value_or("");
        Ui::Fill(m_destinationSuggestions, BuildOptions(DestinationsFor(origin), Ui::S(text)));
    }

    void SearchViewModel::ChooseOrigin(winrt::hstring const& text)
    {
        auto code = Ui::ParseAirportCode(Ui::S(text));
        if (!code) return;
        auto airport = FindAirport(*code);
        if (!airport) return;

        m_originCode = *code;
        SetOriginText(Ui::H(Ui::AirportLabel(*airport)));
        SetErrorMessage(L"");

        if (!Ui::Trim(Ui::S(m_destinationText)).empty() &&
            !Resolve(Ui::S(m_destinationText), DestinationsFor(m_originCode)))
        {
            m_destinationCode.clear();
            SetDestinationText(L"");
        }
    }

    void SearchViewModel::ChooseDestination(winrt::hstring const& text)
    {
        auto code = Ui::ParseAirportCode(Ui::S(text));
        if (!code) return;
        auto airport = FindAirport(*code);
        if (!airport) return;

        m_destinationCode = *code;
        SetDestinationText(Ui::H(Ui::AirportLabel(*airport)));
        SetErrorMessage(L"");
    }

    void SearchViewModel::Swap()
    {
        std::swap(m_originText, m_destinationText);
        std::swap(m_originCode, m_destinationCode);
        RaiseMany({ L"OriginText", L"DestinationText" });
    }

    void SearchViewModel::Search()
    {
        SetErrorMessage(L"");
        auto origin = Resolve(Ui::S(m_originText), m_airports);
        if (!origin) { SetError("Please choose a departure city from the list."); return; }
        auto destination = Resolve(Ui::S(m_destinationText), m_airports);
        if (!destination) { SetError("Please choose a destination city from the list."); return; }
        if (*origin == *destination) { SetError("Departure and destination must be different."); return; }

        int32_t today = AppHost::Get<IClock>()->TodayLocal();
        int32_t depart = Ui::FromDateRef(m_departDate);
        if (!depart) { SetError("Please choose a departure date."); return; }
        if (depart < today) { SetError("The departure date cannot be in the past."); return; }

        int32_t returnDate = 0;
        if (m_tripType == 1)
        {
            returnDate = Ui::FromDateRef(m_returnDate);
            if (!returnDate) { SetError("Please choose a return date."); return; }
            if (returnDate < depart) { SetError("The return date must be on or after the departure date."); return; }
        }

        auto& state = AppState::Get();
        state.ClearSelection();
        state.hasSearch = true;
        state.roundTrip = m_tripType == 1;
        state.fromCode = *origin;
        state.toCode = *destination;
        state.departDate = depart;
        state.returnDate = returnDate;
        state.passengers = std::clamp(m_passengerIndex + 1, 1, kMaxPassengersPerBooking);
        state.airlineCode = (m_airlineIndex > 0 && m_airlineIndex <= static_cast<int32_t>(m_airlines.size()))
            ? m_airlines[m_airlineIndex - 1].code : "";
        NavigationService::Navigate(AppPage::Results);
    }
}

#include "pch.h"
#include "CheckoutViewModel.h"
#if __has_include("CheckoutViewModel.g.cpp")
#include "CheckoutViewModel.g.cpp"
#endif

#include "AppState.h"
#include "NavigationService.h"
#include "PassengerSlot.h"
#include "../Services/Headers/BookingService.h"
#include "../Services/Headers/CustomerService.h"
#include "../Services/Headers/PaymentService.h"
#include "../Services/Headers/UserSession.h"

#include <cctype>
#include <set>

namespace
{
    std::string Describe(std::string const& label, SelectedFlight const& f)
    {
        auto const& o = f.offer;
        return label + ": " + o.flightNumber + " " + o.airline.name + "  ·  " + Ui::AirportLabel(o.from) +
               " → " + Ui::AirportLabel(o.to) + "\n" + Ui::LongDate(o.departureDate) + "  " +
               Ui::FlightTimes(o) + "  ·  " + TimeUtil::FormatDuration(o.durationMinutes) + "  ·  " +
               ::ToString(f.seatClass) + "  ·  " + ::FormatMoney(f.fareCents) + " per person";
    }

    bool ParseExpiry(std::string const& text, int& month, int& year)
    {
        std::string digits, before;
        bool slash = false;
        for (char c : text)
        {
            if (c == '/') { slash = true; continue; }
            if (std::isdigit(static_cast<unsigned char>(c)))
            {
                digits += c;
                if (!slash) before += c;
            }
            else if (!std::isspace(static_cast<unsigned char>(c))) return false;
        }
        std::string mm, yy;
        if (slash) { mm = before; yy = digits.substr(before.size()); }
        else if (digits.size() == 4 || digits.size() == 6) { mm = digits.substr(0, 2); yy = digits.substr(2); }
        else return false;
        if (mm.empty() || mm.size() > 2 || (yy.size() != 2 && yy.size() != 4)) return false;
        month = std::stoi(mm);
        year = std::stoi(yy);
        if (yy.size() == 2) year += 2000;
        return month >= 1 && month <= 12;
    }
}

namespace winrt::Flight_Reservation_System::implementation
{
    CheckoutViewModel::CheckoutViewModel()
    {
        auto const& state = AppState::Get();
        auto user = AppHost::Get<UserSession>()->CurrentUser();
        if (!user)
        {
            m_errorMessage = Ui::H("Please sign in to continue.");
            return;
        }
        if (!state.outbound)
        {
            m_errorMessage = Ui::H("No flight selected. Please search for a flight first.");
            return;
        }

        m_passengerCount = state.passengers;
        std::string text = Describe(state.inbound ? "Departing" : "Flight", *state.outbound);
        int64_t perPerson = state.outbound->fareCents;
        if (state.inbound)
        {
            text += "\n\n" + Describe("Returning", *state.inbound);
            perPerson += state.inbound->fareCents;
        }
        m_flightText = Ui::H(text);
        m_priceText = Ui::H("Total for " + Ui::Passengers(m_passengerCount) + ": " +
                            ::FormatMoney(perPerson * m_passengerCount));

        bool canSave = false;
        auto error = Ui::Try([&] {
            auto customers = AppHost::Get<CustomerService>();
            m_frequent = customers->GetBookablePassengers();
            canSave = customers->CanSaveMorePassengers();
        });
        std::string hint = "Choose a frequent passenger, or select \"New passenger\" and enter their details. "
                           "Frequent passengers: " + std::to_string(m_frequent.size()) + " of " +
                           std::to_string(kMaxFrequentPassengers) + " (including you).";
        if (!canSave) hint += " Your list is full, so new passengers can't be saved.";
        m_frequentHint = Ui::H(hint);

        int newOption = static_cast<int>(m_frequent.size());
        for (int i = 0; i < m_passengerCount; ++i)
        {
            auto slot = winrt::make<implementation::PassengerSlot>();
            int defaultOption = (i == 0 && !m_frequent.empty()) ? 0 : newOption;
            winrt::get_self<implementation::PassengerSlot>(slot)->Init(i + 1, m_frequent, defaultOption, canSave);
            m_passengers.Append(slot);
        }

        if (!m_frequent.empty()) m_cardHolder = Ui::H(m_frequent.front().FullName());
        m_canConfirm = error.empty();
        if (!error.empty()) m_errorMessage = Ui::H(error);
    }

    void CheckoutViewModel::Fail(std::string const& message)
    {
        SetErrorMessage(Ui::H(message));
    }

    void CheckoutViewModel::Confirm()
    {
        if (!m_canConfirm) return;
        SetErrorMessage(L"");
        auto& state = AppState::Get();
        if (!state.outbound) { Fail("No flight selected."); return; }

        std::vector<implementation::PassengerSlot*> slots;
        for (auto const& obj : m_passengers)
            slots.push_back(winrt::get_self<implementation::PassengerSlot>(obj.as<winrt::Flight_Reservation_System::PassengerSlot>()));

        std::set<int64_t> chosen;
        int newSaves = 0;
        for (auto* slot : slots)
        {
            int64_t id = slot->ChosenCustomerId();
            if (id != 0)
            {
                if (!chosen.insert(id).second)
                {
                    Fail(slot->Label() + ": this frequent passenger is already selected for another seat.");
                    return;
                }
                continue;
            }
            auto c = slot->FormCustomer();
            if (c.firstName.empty() || c.lastName.empty())
            {
                Fail(slot->Label() + ": please enter the passenger's first and last name.");
                return;
            }
            if (slot->WantsSave() && slot->CreatedCustomerId() == 0) ++newSaves;
        }
        if (newSaves > kMaxFrequentPassengers - static_cast<int>(m_frequent.size()))
        {
            Fail("You can save up to " + std::to_string(kMaxFrequentPassengers) +
                 " frequent passengers including yourself. Untick \"Save as frequent passenger\" for some passengers.");
            return;
        }

        PaymentRequest payment;
        payment.method = m_paymentMethodIndex == 1 ? ::PaymentMethod::DebitCard : ::PaymentMethod::CreditCard;
        payment.cardHolder = Ui::Trim(Ui::S(m_cardHolder));
        payment.cardNumber = Ui::S(m_cardNumber);
        payment.cvv = Ui::Trim(Ui::S(m_cvv));
        if (!ParseExpiry(Ui::S(m_expiry), payment.expiryMonth, payment.expiryYear))
        {
            Fail("Please enter the card expiry date as MM/YY.");
            return;
        }
        auto error = Ui::Try([&] { AppHost::Get<PaymentService>()->ValidateRequest(payment); });
        if (!error.empty()) { Fail(error); return; }

        SetCanConfirm(false);

        std::vector<int64_t> passengerIds;
        error = Ui::Try([&] {
            auto customers = AppHost::Get<CustomerService>();
            for (auto* slot : slots)
            {
                int64_t id = slot->ChosenCustomerId();
                if (id == 0) id = slot->CreatedCustomerId();
                if (id == 0)
                {
                    id = customers->AddPassenger(slot->FormCustomer(), slot->WantsSave()).id;
                    slot->RememberCreated(id);
                }
                passengerIds.push_back(id);
            }
        });
        if (!error.empty())
        {
            SetCanConfirm(true);
            Fail(error);
            return;
        }

        auto bookings = AppHost::Get<BookingService>();
        auto payments = AppHost::Get<PaymentService>();
        std::vector<int64_t> created;
        std::vector<BookingDetails> completed;
        error = Ui::Try([&] {
            std::vector<SelectedFlight const*> legs{ &*state.outbound };
            if (state.inbound) legs.push_back(&*state.inbound);
            for (auto const* leg : legs)
            {
                BookingRequest request;
                request.flightId = leg->offer.flightId;
                request.date = leg->offer.departureDate;
                request.seatClass = leg->seatClass;
                for (int64_t id : passengerIds) request.passengers.push_back(PassengerSeatRequest{ id, std::nullopt });
                created.push_back(bookings->CreateBooking(request).booking.id);
            }
            for (int64_t id : created) completed.push_back(payments->PayBooking(id, payment));
        });
        if (!error.empty())
        {
            for (int64_t id : created) Ui::Try([&] { bookings->CancelBooking(id); });
            SetCanConfirm(true);
            Fail(error + (created.empty() ? "" : " The booking was not completed; any amount charged has been refunded."));
            return;
        }

        std::string digits = PaymentService::DigitsOnly(payment.cardNumber);
        std::string summary;
        for (auto const& d : completed)
        {
            summary += "Confirmation number: " + d.booking.confirmationCode + "\n";
            summary += d.flight.flightNumber + " " + d.flight.airline.name + "  ·  " +
                       Ui::AirportLabel(d.flight.from) + " → " + Ui::AirportLabel(d.flight.to) + "\n";
            summary += Ui::LongDate(d.flight.departureDate) + "  " + Ui::FlightTimes(d.flight) + "\n";
            for (auto const& r : d.reservations)
                summary += "    " + r.passenger.FullName() + "  ·  seat " + r.seatLabel + "  ·  " +
                           ::ToString(r.reservation.seatClass) + "\n";
            summary += "Paid " + ::FormatMoney(d.paidCents) + "\n\n";
        }
        summary += "Charged to " + PaymentService::CardBrand(digits) + " ending in " +
                   digits.substr(digits.size() >= 4 ? digits.size() - 4 : 0) + " (simulated payment).";

        state.confirmationText = summary;
        state.ClearSelection();
        NavigationService::Navigate(AppPage::Confirmation);
    }

    void CheckoutViewModel::BackToResults()
    {
        auto& state = AppState::Get();
        state.resultsLeg = state.roundTrip ? 1 : 0;
        NavigationService::Navigate(AppPage::Results);
    }
}

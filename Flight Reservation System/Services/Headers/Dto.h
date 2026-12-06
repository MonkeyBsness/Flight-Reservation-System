#pragma once

#include "../../Common/Errors.h"
#include "../../Models/AircraftType.h"
#include "../../Models/Airport.h"
#include "../../Models/Customer.h"
#include "../../Models/Enums.h"
#include "../../Models/Flight.h"
#include "../../Models/Payment.h"
#include "../../Models/Reservation.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

inline constexpr int kMaxPassengersPerBooking = 5;
inline constexpr int kMaxFrequentPassengers = 5;

struct UserInfo
{
    int64_t     id = 0;
    std::string username;
    UserRole    role = UserRole::Customer;
    int64_t     selfCustomerId = 0;
    bool        isActive = true;
    int64_t     createdAt = 0;
};

struct RegisterRequest
{
    std::string            username;
    std::string            password;
    std::string            firstName;
    std::string            lastName;
    std::string            email;
    std::string            phoneNumber;
    std::optional<int32_t> dateOfBirth;
};

struct FlightSearchCriteria
{
    std::string                fromAirport;
    std::string                toAirport;
    int32_t                    date = 0;
    int                        passengers = 1;
    std::optional<std::string> airlineCode;
    std::optional<int>         earliestDeparture;
    std::optional<int>         latestDeparture;
    std::optional<SeatClass>   seatClass;
};

struct FlightSummary
{
    int64_t     flightId = 0;
    std::string flightNumber;
    Airline     airline;
    Airport     from;
    Airport     to;
    int32_t     departureDate = 0;
    int         departureMinutes = 0;
    int32_t     arrivalDate = 0;
    int         arrivalMinutes = 0;
    int         durationMinutes = 0;
    std::string aircraftCode;
    std::string aircraftName;
    bool        isCancelled = false;
};

struct CabinAvailability
{
    SeatClass seatClass = SeatClass::Economy;
    int       totalSeats = 0;
    int       availableSeats = 0;
    int64_t   fareCents = 0;
};

struct FlightOffer : FlightSummary
{
    std::vector<CabinAvailability> cabins;

    const CabinAvailability* Cabin(SeatClass c) const
    {
        for (const auto& cab : cabins)
            if (cab.seatClass == c) return &cab;
        return nullptr;
    }
    int TotalAvailable() const
    {
        int n = 0;
        for (const auto& cab : cabins) n += cab.availableSeats;
        return n;
    }
};

struct FlightScheduleView
{
    Flight      flight;
    Airline     airline;
    Airport     from;
    Airport     to;
    std::string aircraftName;
    int         totalSeats = 0;
    std::string daysText;
};

struct SeatInfo
{
    int         index = 0;
    int         row = 0;
    char        letter = 'A';
    int         column = 0;
    std::string label;
    SeatClass   seatClass = SeatClass::Economy;
    bool        isOccupied = false;
};

struct SeatMapRow
{
    int                   rowNumber = 0;
    SeatClass             seatClass = SeatClass::Economy;
    std::string           layout;
    std::vector<SeatInfo> seats;
};

struct SeatMap
{
    int64_t                 flightId = 0;
    int32_t                 date = 0;
    std::string             aircraftCode;
    int                     totalSeats = 0;
    int                     availableSeats = 0;
    std::vector<SeatMapRow> rows;
    std::vector<bool>       occupancy;
};

struct PassengerSeatRequest
{
    int64_t            customerId = 0;
    std::optional<int> seatIndex;
};

struct BookingRequest
{
    int64_t                           flightId = 0;
    int32_t                           date = 0;
    SeatClass                         seatClass = SeatClass::Economy;
    std::vector<PassengerSeatRequest> passengers;
};

struct ReservationDetails
{
    Reservation reservation;
    Customer    passenger;
    std::string seatLabel;
};

struct BookingDetails
{
    Booking                         booking;
    std::string                     bookedByUsername;
    FlightSummary                   flight;
    std::vector<ReservationDetails> reservations;
    std::vector<Payment>            payments;
    int64_t                         totalCents = 0;
    int64_t                         paidCents = 0;
    int64_t                         balanceDueCents = 0;
    bool                            canPay = false;
    bool                            canCancel = false;
    bool                            canModify = false;
};

struct BookingSummary
{
    int64_t       bookingId = 0;
    std::string   confirmationCode;
    BookingStatus status = BookingStatus::PendingPayment;
    FlightSummary flight;
    int           passengerCount = 0;
    std::string   passengerNames;
    int64_t       totalCents = 0;
    int64_t       createdAt = 0;
};

struct ManifestEntry
{
    int64_t           reservationId = 0;
    std::string       confirmationCode;
    Customer          passenger;
    std::string       seatLabel;
    SeatClass         seatClass = SeatClass::Economy;
    ReservationStatus status = ReservationStatus::Held;
};

struct PassengerManifest
{
    FlightSummary              flight;
    std::vector<ManifestEntry> passengers;
};

struct SupportMessageView
{
    int64_t       id = 0;
    std::string   username;
    std::string   bookingCode;
    std::string   body;
    SupportStatus status = SupportStatus::Open;
    std::string   reply;
    std::string   repliedBy;
    int64_t       createdAt = 0;
    int64_t       repliedAt = 0;
};

struct PaymentRequest
{
    PaymentMethod method = PaymentMethod::CreditCard;
    std::string   cardHolder;
    std::string   cardNumber;
    int           expiryMonth = 0;
    int           expiryYear = 0;
    std::string   cvv;
};

// Formats an amount in cents as a dollar string (e.g., 1250 -> "$12.50").
inline std::string FormatMoney(int64_t cents)
{
    std::string sign = cents < 0 ? "-" : "";
    if (cents < 0) cents = -cents;
    std::string fraction = std::to_string(cents % 100);
    if (fraction.size() < 2) fraction = "0" + fraction;
    return sign + "$" + std::to_string(cents / 100) + "." + fraction;
}

#pragma once

#include "../../Common/Clock.h"
#include "../../Data/DatabaseManager.h"
#include "../../Repositories/ICustomerRepository.h"
#include "../../Repositories/IFlightRepository.h"
#include "../../Repositories/IPaymentRepository.h"
#include "../../Repositories/IReservationRepository.h"
#include "../../Repositories/IUserRepository.h"
#include "CustomerService.h"
#include "Dto.h"
#include "FlightService.h"
#include "PricingPolicy.h"
#include "UserSession.h"

#include <memory>
#include <random>
#include <vector>

// Core booking workflow: seat holds, lookups, cancellations, seat/flight changes, and manifests.
class BookingService
{
public:
    static constexpr int kHoldMinutes = 15;
    static constexpr int kMaxPassengers = kMaxPassengersPerBooking;

    BookingService(std::shared_ptr<DatabaseManager> db,
                   std::shared_ptr<FlightService> flightService,
                   std::shared_ptr<CustomerService> customerService,
                   std::shared_ptr<IFlightRepository> flights,
                   std::shared_ptr<IReservationRepository> reservations,
                   std::shared_ptr<ICustomerRepository> customers,
                   std::shared_ptr<IUserRepository> users,
                   std::shared_ptr<IPaymentRepository> payments,
                   std::shared_ptr<IPricingPolicy> pricing,
                   std::shared_ptr<UserSession> session,
                   std::shared_ptr<IClock> clock);

    // Reserves seats for the requested passengers under a timed payment hold.
    BookingDetails CreateBooking(const BookingRequest& request);

    BookingDetails              GetBooking(int64_t bookingId);
    BookingDetails              GetBookingByCode(const std::string& confirmationCode);
    std::vector<BookingSummary> GetMyBookings();
    std::vector<BookingSummary> GetBookingsForCustomer(int64_t customerId);
    std::vector<BookingSummary> SearchBookings(const std::string& keyword);

    // Cancels an entire booking and records any applicable refund.
    BookingDetails CancelBooking(int64_t bookingId);
    BookingDetails CancelReservation(int64_t reservationId);
    // Moves a passenger reservation to another available seat on the same flight.
    BookingDetails ChangeSeat(int64_t reservationId, int newSeatIndex);
    // Rebooks all active reservations in a booking onto a different flight or date.
    BookingDetails ChangeFlight(int64_t bookingId, int64_t newFlightId, int32_t newDate);

    PassengerManifest GetPassengerManifest(int64_t flightId, int32_t date);
    // Staff-only: cancels a dated flight instance and refunds affected bookings.
    int CancelFlightDate(int64_t flightId, int32_t date);

    // Loads a booking after verifying the current user is allowed to view or modify it.
    Booking        RequireAccessibleBooking(int64_t bookingId, bool forModification);
    BookingDetails LoadDetails(const Booking& booking);
    int64_t        NetPaid(int64_t bookingId);

private:
    struct FlightContext
    {
        Flight         flight;
        FlightInstance instance;
        AircraftType   aircraft;
    };

    FlightContext LoadContext(int64_t reservedFlightId);
    FlightContext LoadBookingContext(int64_t bookingId);
    BookingSummary ToSummary(const BookingDetails& d);
    std::vector<BookingSummary> ToSummaries(const std::vector<Booking>& bookings);
    std::string GenerateConfirmationCode();
    bool CanView(const Booking& booking, const UserInfo& user);
    bool CanModify(const Booking& booking, const UserInfo& user);
    void RecordAdjustment(int64_t bookingId, PaymentType type, int64_t amountCents);
    std::vector<int> AutoAssignSeats(const AircraftType& type, SeatClass seatClass,
                                     const std::vector<bool>& occupied, int count);

    std::shared_ptr<DatabaseManager>        m_db;
    std::shared_ptr<FlightService>          m_flightService;
    std::shared_ptr<CustomerService>        m_customerService;
    std::shared_ptr<IFlightRepository>      m_flights;
    std::shared_ptr<IReservationRepository> m_reservations;
    std::shared_ptr<ICustomerRepository>    m_customers;
    std::shared_ptr<IUserRepository>        m_users;
    std::shared_ptr<IPaymentRepository>     m_payments;
    std::shared_ptr<IPricingPolicy>         m_pricing;
    std::shared_ptr<UserSession>            m_session;
    std::shared_ptr<IClock>                 m_clock;
    std::mt19937                            m_rng;
};

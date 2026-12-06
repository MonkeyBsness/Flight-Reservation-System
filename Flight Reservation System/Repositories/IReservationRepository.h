#pragma once

#include "../Models/Reservation.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// Persistence interface for bookings, passenger reservations, and seat occupancy.
class IReservationRepository
{
public:
    virtual ~IReservationRepository() = default;

    virtual int64_t                AddBooking(const Booking& booking) = 0;
    virtual std::optional<Booking> FindBookingById(int64_t id) = 0;
    virtual std::optional<Booking> FindBookingByCode(const std::string& code) = 0;
    virtual bool                   ConfirmationCodeExists(const std::string& code) = 0;
    virtual void                   UpdateBookingStatus(int64_t id, BookingStatus status) = 0;
    virtual std::vector<Booking>   FindBookingsForUser(int64_t userId, int64_t selfCustomerId) = 0;
    virtual std::vector<Booking>   FindBookingsForCustomer(int64_t customerId) = 0;
    virtual std::vector<Booking>   FindBookingsByPassengerName(const std::string& keyword, int limit) = 0;
    virtual std::vector<Booking>   FindRecentBookings(int limit) = 0;

    virtual int64_t                    AddReservation(const Reservation& r) = 0;
    virtual std::optional<Reservation> FindReservationById(int64_t id) = 0;
    virtual std::vector<Reservation>   FindReservationsByBooking(int64_t bookingId) = 0;
    virtual std::vector<Reservation>   FindActiveReservationsByInstance(int64_t instanceId) = 0;
    virtual void                       UpdateReservation(const Reservation& r) = 0;

    // Returns seat indices currently occupied by active (Held or Confirmed) reservations.
    virtual std::vector<int> FindTakenSeats(int64_t instanceId) = 0;
    virtual std::vector<int32_t> FindDatesWithActiveReservations(int64_t flightId, int32_t fromDate) = 0;

    // Marks unpaid bookings past their hold deadline as Expired and returns their IDs.
    virtual std::vector<int64_t> ExpireStaleHolds(int64_t nowUnix) = 0;
};

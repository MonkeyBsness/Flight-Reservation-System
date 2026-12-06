#include "pch.h"
#include "Headers/BookingService.h"
#include "Headers/SeatLayoutService.h"
#include "Headers/Validation.h"

#include <algorithm>
#include <set>

BookingService::BookingService(std::shared_ptr<DatabaseManager> db,
                               std::shared_ptr<FlightService> flightService,
                               std::shared_ptr<CustomerService> customerService,
                               std::shared_ptr<IFlightRepository> flights,
                               std::shared_ptr<IReservationRepository> reservations,
                               std::shared_ptr<ICustomerRepository> customers,
                               std::shared_ptr<IUserRepository> users,
                               std::shared_ptr<IPaymentRepository> payments,
                               std::shared_ptr<IPricingPolicy> pricing,
                               std::shared_ptr<UserSession> session,
                               std::shared_ptr<IClock> clock)
    : m_db(std::move(db)), m_flightService(std::move(flightService)), m_customerService(std::move(customerService)),
      m_flights(std::move(flights)), m_reservations(std::move(reservations)), m_customers(std::move(customers)),
      m_users(std::move(users)), m_payments(std::move(payments)), m_pricing(std::move(pricing)),
      m_session(std::move(session)), m_clock(std::move(clock)), m_rng(std::random_device{}())
{
}

std::string BookingService::GenerateConfirmationCode()
{
    static const char kAlphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    std::uniform_int_distribution<int> dist(0, static_cast<int>(sizeof(kAlphabet)) - 2);
    for (int attempt = 0; attempt < 100; ++attempt)
    {
        std::string code;
        for (int i = 0; i < 6; ++i) code += kAlphabet[dist(m_rng)];
        if (!m_reservations->ConfirmationCodeExists(code)) return code;
    }
    throw AppError(ErrorCode::Internal, "Could not generate a confirmation code.");
}

bool BookingService::CanModify(const Booking& booking, const UserInfo& user)
{
    return user.role != UserRole::Customer || booking.userId == user.id;
}

bool BookingService::CanView(const Booking& booking, const UserInfo& user)
{
    if (CanModify(booking, user)) return true;
    for (const auto& r : m_reservations->FindReservationsByBooking(booking.id))
        if (r.customerId == user.selfCustomerId) return true;
    return false;
}

Booking BookingService::RequireAccessibleBooking(int64_t bookingId, bool forModification)
{
    auto me = m_session->RequireUser();
    auto booking = m_reservations->FindBookingById(bookingId);
    if (!booking) throw NotFoundError("Booking not found.");
    bool allowed = forModification ? CanModify(*booking, me) : CanView(*booking, me);
    if (!allowed) throw ForbiddenError("You do not have access to this booking.");
    return *booking;
}

BookingService::FlightContext BookingService::LoadContext(int64_t reservedFlightId)
{
    FlightContext ctx;
    auto inst = m_flights->FindInstanceById(reservedFlightId);
    if (!inst) throw NotFoundError("Flight instance not found.");
    ctx.instance = *inst;
    auto flight = m_flights->FindById(inst->flightId);
    if (!flight) throw NotFoundError("Flight not found.");
    ctx.flight = *flight;
    ctx.aircraft = m_flightService->RequireAircraft(flight->aircraftType);
    return ctx;
}

BookingService::FlightContext BookingService::LoadBookingContext(int64_t bookingId)
{
    auto list = m_reservations->FindReservationsByBooking(bookingId);
    if (list.empty()) throw NotFoundError("Booking has no reservations.");
    return LoadContext(list.front().reservedFlightId);
}

int64_t BookingService::NetPaid(int64_t bookingId)
{
    int64_t net = 0;
    for (const auto& p : m_payments->FindByBooking(bookingId))
    {
        if (p.status != PaymentStatus::Succeeded) continue;
        net += p.type == PaymentType::Charge ? p.amountCents : -p.amountCents;
    }
    return net;
}

void BookingService::RecordAdjustment(int64_t bookingId, PaymentType type, int64_t amountCents)
{
    if (amountCents <= 0) return;
    Payment p;
    p.bookingId = bookingId;
    p.type = type;
    p.amountCents = amountCents;
    p.status = PaymentStatus::Succeeded;
    p.createdAt = m_clock->NowUnix();
    auto history = m_payments->FindByBooking(bookingId);
    for (auto it = history.rbegin(); it != history.rend(); ++it)
    {
        if (it->type == PaymentType::Charge && it->status == PaymentStatus::Succeeded)
        {
            p.method = it->method;
            p.cardHolder = it->cardHolder;
            p.cardLast4 = it->cardLast4;
            break;
        }
    }
    m_payments->Add(p);
}

std::vector<int> BookingService::AutoAssignSeats(const AircraftType& type, SeatClass seatClass,
                                                 const std::vector<bool>& occupied, int count)
{
    if (count <= 0) return {};
    auto seats = SeatLayoutService::EnumerateSeats(type);

    for (size_t i = 0; i < seats.size(); ++i)
    {
        if (seats[i].seatClass != seatClass) continue;
        std::vector<int> run;
        for (size_t j = i; j < seats.size() && seats[j].row == seats[i].row; ++j)
        {
            if (occupied[seats[j].index]) break;
            run.push_back(seats[j].index);
            if (static_cast<int>(run.size()) == count) return run;
        }
    }
    std::vector<int> result;
    for (const auto& s : seats)
    {
        if (s.seatClass != seatClass || occupied[s.index]) continue;
        result.push_back(s.index);
        if (static_cast<int>(result.size()) == count) return result;
    }
    throw ConflictError("Not enough " + ToString(seatClass) + " seats are available on this flight.");
}

BookingDetails BookingService::LoadDetails(const Booking& booking)
{
    BookingDetails d;
    d.booking = booking;
    if (auto u = m_users->FindById(booking.userId)) d.bookedByUsername = u->username;

    auto reservations = m_reservations->FindReservationsByBooking(booking.id);
    bool departed = false;
    if (!reservations.empty())
    {
        auto ctx = LoadContext(reservations.front().reservedFlightId);
        d.flight = m_flightService->BuildSummary(ctx.flight, ctx.instance.departureDate);
        departed = m_flightService->HasDeparted(ctx.flight, ctx.instance.departureDate);
        for (const auto& r : reservations)
        {
            ReservationDetails rd;
            rd.reservation = r;
            if (auto c = m_customers->FindById(r.customerId)) rd.passenger = *c;
            rd.seatLabel = SeatLayoutService::Label(ctx.aircraft, r.seatIndex);
            if (IsActive(r.status)) d.totalCents += r.priceCents;
            d.reservations.push_back(std::move(rd));
        }
    }

    d.payments = m_payments->FindByBooking(booking.id);
    d.paidCents = NetPaid(booking.id);
    if (booking.status == BookingStatus::PendingPayment)
        d.balanceDueCents = d.totalCents > d.paidCents ? d.totalCents - d.paidCents : 0;

    bool open = booking.status == BookingStatus::PendingPayment || booking.status == BookingStatus::Confirmed;
    auto me = m_session->CurrentUser();
    bool mayModify = me && CanModify(booking, *me);
    d.canPay = booking.status == BookingStatus::PendingPayment && !departed && !d.flight.isCancelled && mayModify;
    d.canCancel = open && !departed && mayModify;
    d.canModify = open && !departed && !d.flight.isCancelled && mayModify;
    return d;
}

BookingSummary BookingService::ToSummary(const BookingDetails& d)
{
    BookingSummary s;
    s.bookingId = d.booking.id;
    s.confirmationCode = d.booking.confirmationCode;
    s.status = d.booking.status;
    s.flight = d.flight;
    s.totalCents = d.totalCents;
    s.createdAt = d.booking.createdAt;
    bool open = d.booking.status == BookingStatus::PendingPayment || d.booking.status == BookingStatus::Confirmed;
    for (const auto& r : d.reservations)
    {
        if (open && !IsActive(r.reservation.status))
            continue;
        if (!s.passengerNames.empty()) s.passengerNames += ", ";
        s.passengerNames += r.passenger.FullName();
        ++s.passengerCount;
    }
    return s;
}

std::vector<BookingSummary> BookingService::ToSummaries(const std::vector<Booking>& bookings)
{
    std::vector<BookingSummary> out;
    for (const auto& b : bookings) out.push_back(ToSummary(LoadDetails(b)));
    return out;
}

BookingDetails BookingService::CreateBooking(const BookingRequest& request)
{
    auto me = m_session->RequireUser();

    int count = static_cast<int>(request.passengers.size());
    if (count < 1 || count > kMaxPassengers)
        throw ValidationError("A booking must have between 1 and " + std::to_string(kMaxPassengers) + " passengers.");
    if (!DateUtil::IsValid(request.date))
        throw ValidationError("Please choose a valid travel date.");

    std::set<int64_t> customerIds;
    for (const auto& p : request.passengers)
    {
        if (!customerIds.insert(p.customerId).second)
            throw ValidationError("The same passenger was added twice.");
        if (!m_customerService->CanActFor(p.customerId))
            throw ForbiddenError("You can only book for yourself or your saved passengers.");
    }

    int64_t bookingId = 0;
    try
    {
        DatabaseManager::Transaction tx(*m_db);
        int64_t now = m_clock->NowUnix();
        m_reservations->ExpireStaleHolds(now);

        auto flight = m_flights->FindById(request.flightId);
        if (!flight) throw NotFoundError("Flight not found.");
        if (!flight->OperatesOn(request.date))
            throw ValidationError("This flight does not operate on " + DateUtil::Format(request.date) + ".");
        if (m_flightService->HasDeparted(*flight, request.date))
            throw ConflictError("This flight has already departed.");

        auto aircraft = m_flightService->RequireAircraft(flight->aircraftType);
        if (SeatLayoutService::SeatCount(aircraft, request.seatClass) == 0)
            throw ValidationError("This flight has no " + ToString(request.seatClass) + " cabin.");

        auto instance = m_flights->GetOrCreateInstance(flight->id, request.date);
        if (instance.status == FlightInstanceStatus::Cancelled)
            throw ConflictError("This flight has been cancelled on the selected date.");

        auto seats = SeatLayoutService::EnumerateSeats(aircraft);
        std::vector<bool> occupied(seats.size(), false);
        for (int idx : m_reservations->FindTakenSeats(instance.id))
            if (idx >= 0 && idx < static_cast<int>(occupied.size())) occupied[idx] = true;

        std::set<int64_t> alreadyOnFlight;
        for (const auto& r : m_reservations->FindActiveReservationsByInstance(instance.id))
            alreadyOnFlight.insert(r.customerId);

        std::vector<int> assigned(count, -1);
        int autoCount = 0;
        for (int i = 0; i < count; ++i)
        {
            const auto& p = request.passengers[i];
            auto customer = m_customers->FindById(p.customerId);
            if (!customer) throw NotFoundError("Passenger not found.");
            if (alreadyOnFlight.count(p.customerId))
                throw ConflictError(customer->FullName() + " already has a seat on this flight.");

            if (!p.seatIndex) { ++autoCount; continue; }
            int idx = *p.seatIndex;
            if (idx < 0 || idx >= static_cast<int>(seats.size()))
                throw ValidationError("Invalid seat selection.");
            if (seats[idx].seatClass != request.seatClass)
                throw ValidationError("Seat " + seats[idx].label + " is not in the " + ToString(request.seatClass) + " cabin.");
            if (occupied[idx])
                throw ConflictError("Seat " + seats[idx].label + " is no longer available.");
            occupied[idx] = true;
            assigned[i] = idx;
        }

        auto autoSeats = AutoAssignSeats(aircraft, request.seatClass, occupied, autoCount);
        for (int i = 0, k = 0; i < count; ++i)
            if (assigned[i] < 0) assigned[i] = autoSeats[k++];

        Booking booking;
        booking.confirmationCode = GenerateConfirmationCode();
        booking.userId = me.id;
        booking.status = BookingStatus::PendingPayment;
        booking.createdAt = now;
        booking.holdExpiresAt = now + kHoldMinutes * 60;
        bookingId = m_reservations->AddBooking(booking);

        int64_t fare = m_pricing->FareFor(*flight, request.seatClass, request.date);
        for (int i = 0; i < count; ++i)
        {
            Reservation r;
            r.bookingId = bookingId;
            r.customerId = request.passengers[i].customerId;
            r.reservedFlightId = instance.id;
            r.seatClass = request.seatClass;
            r.seatIndex = assigned[i];
            r.priceCents = fare;
            r.status = ReservationStatus::Held;
            m_reservations->AddReservation(r);
        }
        tx.Commit();
    }
    catch (const SqliteError& e)
    {
        if (e.IsConstraint()) throw ConflictError("One of the selected seats was just taken. Please choose again.");
        throw;
    }

    auto lock = m_db->Lock();
    return LoadDetails(*m_reservations->FindBookingById(bookingId));
}

BookingDetails BookingService::GetBooking(int64_t bookingId)
{
    m_flightService->ReleaseExpiredHolds();
    auto lock = m_db->Lock();
    return LoadDetails(RequireAccessibleBooking(bookingId, false));
}

BookingDetails BookingService::GetBookingByCode(const std::string& confirmationCode)
{
    m_session->RequireUser();
    m_flightService->ReleaseExpiredHolds();
    auto lock = m_db->Lock();
    auto booking = m_reservations->FindBookingByCode(Validation::ToUpper(Validation::Trim(confirmationCode)));
    if (!booking) throw NotFoundError("No booking found with that confirmation number.");
    return LoadDetails(RequireAccessibleBooking(booking->id, false));
}

std::vector<BookingSummary> BookingService::GetMyBookings()
{
    auto me = m_session->RequireUser();
    m_flightService->ReleaseExpiredHolds();
    auto lock = m_db->Lock();
    return ToSummaries(m_reservations->FindBookingsForUser(me.id, me.selfCustomerId));
}

std::vector<BookingSummary> BookingService::GetBookingsForCustomer(int64_t customerId)
{
    m_session->RequireStaff();
    m_flightService->ReleaseExpiredHolds();
    auto lock = m_db->Lock();
    return ToSummaries(m_reservations->FindBookingsForCustomer(customerId));
}

std::vector<BookingSummary> BookingService::SearchBookings(const std::string& keyword)
{
    m_session->RequireStaff();
    m_flightService->ReleaseExpiredHolds();
    auto lock = m_db->Lock();
    auto k = Validation::Trim(keyword);
    if (k.empty()) return ToSummaries(m_reservations->FindRecentBookings(50));

    std::vector<Booking> found;
    if (auto byCode = m_reservations->FindBookingByCode(Validation::ToUpper(k))) found.push_back(*byCode);
    for (auto& b : m_reservations->FindBookingsByPassengerName(k, 50))
        if (found.empty() || found.front().id != b.id) found.push_back(std::move(b));
    return ToSummaries(found);
}

BookingDetails BookingService::CancelBooking(int64_t bookingId)
{
    {
        DatabaseManager::Transaction tx(*m_db);
        m_reservations->ExpireStaleHolds(m_clock->NowUnix());
        auto booking = RequireAccessibleBooking(bookingId, true);
        if (booking.status == BookingStatus::Cancelled) throw ConflictError("This booking is already cancelled.");
        if (booking.status == BookingStatus::Expired) throw ConflictError("This booking has expired.");

        auto ctx = LoadBookingContext(bookingId);
        if (m_flightService->HasDeparted(ctx.flight, ctx.instance.departureDate))
            throw ConflictError("The flight has already departed and can no longer be cancelled.");

        for (auto r : m_reservations->FindReservationsByBooking(bookingId))
        {
            if (!IsActive(r.status)) continue;
            r.status = ReservationStatus::Cancelled;
            m_reservations->UpdateReservation(r);
        }
        m_reservations->UpdateBookingStatus(bookingId, BookingStatus::Cancelled);
        RecordAdjustment(bookingId, PaymentType::Refund, NetPaid(bookingId));
        tx.Commit();
    }
    auto lock = m_db->Lock();
    return LoadDetails(*m_reservations->FindBookingById(bookingId));
}

BookingDetails BookingService::CancelReservation(int64_t reservationId)
{
    int64_t bookingId = 0;
    {
        DatabaseManager::Transaction tx(*m_db);
        m_reservations->ExpireStaleHolds(m_clock->NowUnix());
        auto r = m_reservations->FindReservationById(reservationId);
        if (!r) throw NotFoundError("Reservation not found.");
        bookingId = r->bookingId;
        auto booking = RequireAccessibleBooking(bookingId, true);
        if (!IsActive(r->status)) throw ConflictError("This passenger's seat is already cancelled.");

        auto ctx = LoadContext(r->reservedFlightId);
        if (m_flightService->HasDeparted(ctx.flight, ctx.instance.departureDate))
            throw ConflictError("The flight has already departed and can no longer be changed.");

        r->status = ReservationStatus::Cancelled;
        m_reservations->UpdateReservation(*r);

        if (booking.status == BookingStatus::Confirmed)
        {
            int64_t paid = NetPaid(bookingId);
            RecordAdjustment(bookingId, PaymentType::Refund, r->priceCents < paid ? r->priceCents : paid);
        }

        bool anyActive = false;
        for (const auto& other : m_reservations->FindReservationsByBooking(bookingId))
            anyActive = anyActive || IsActive(other.status);
        if (!anyActive) m_reservations->UpdateBookingStatus(bookingId, BookingStatus::Cancelled);
        tx.Commit();
    }
    auto lock = m_db->Lock();
    return LoadDetails(*m_reservations->FindBookingById(bookingId));
}

BookingDetails BookingService::ChangeSeat(int64_t reservationId, int newSeatIndex)
{
    int64_t bookingId = 0;
    try
    {
        DatabaseManager::Transaction tx(*m_db);
        m_reservations->ExpireStaleHolds(m_clock->NowUnix());
        auto r = m_reservations->FindReservationById(reservationId);
        if (!r) throw NotFoundError("Reservation not found.");
        bookingId = r->bookingId;
        RequireAccessibleBooking(bookingId, true);
        if (!IsActive(r->status)) throw ConflictError("This seat reservation is no longer active.");
        if (r->seatIndex == newSeatIndex) { tx.Commit(); }
        else
        {
            auto ctx = LoadContext(r->reservedFlightId);
            if (m_flightService->HasDeparted(ctx.flight, ctx.instance.departureDate))
                throw ConflictError("The flight has already departed.");

            auto seat = SeatLayoutService::SeatAt(ctx.aircraft, newSeatIndex);
            if (!seat) throw ValidationError("Invalid seat selection.");
            if (seat->seatClass != r->seatClass)
                throw ValidationError("Seat " + seat->label + " is in a different cabin class.");
            auto taken = m_reservations->FindTakenSeats(ctx.instance.id);
            if (std::find(taken.begin(), taken.end(), newSeatIndex) != taken.end())
                throw ConflictError("Seat " + seat->label + " is already taken.");

            r->seatIndex = newSeatIndex;
            m_reservations->UpdateReservation(*r);
            tx.Commit();
        }
    }
    catch (const SqliteError& e)
    {
        if (e.IsConstraint()) throw ConflictError("That seat was just taken. Please choose another one.");
        throw;
    }
    auto lock = m_db->Lock();
    return LoadDetails(*m_reservations->FindBookingById(bookingId));
}

BookingDetails BookingService::ChangeFlight(int64_t bookingId, int64_t newFlightId, int32_t newDate)
{
    try
    {
        DatabaseManager::Transaction tx(*m_db);
        m_reservations->ExpireStaleHolds(m_clock->NowUnix());
        auto booking = RequireAccessibleBooking(bookingId, true);
        if (booking.status != BookingStatus::PendingPayment && booking.status != BookingStatus::Confirmed)
            throw ConflictError("Only active bookings can be changed.");

        auto oldCtx = LoadBookingContext(bookingId);
        if (m_flightService->HasDeparted(oldCtx.flight, oldCtx.instance.departureDate))
            throw ConflictError("The original flight has already departed.");

        auto newFlight = m_flights->FindById(newFlightId);
        if (!newFlight) throw NotFoundError("Flight not found.");
        if (newFlight->fromAirport != oldCtx.flight.fromAirport || newFlight->toAirport != oldCtx.flight.toAirport)
            throw ValidationError("You can only change to a flight on the same route.");
        if (!DateUtil::IsValid(newDate) || !newFlight->OperatesOn(newDate))
            throw ValidationError("The new flight does not operate on the selected date.");
        if (newFlight->id == oldCtx.flight.id && newDate == oldCtx.instance.departureDate)
            throw ValidationError("Please choose a different flight or date.");
        if (m_flightService->HasDeparted(*newFlight, newDate))
            throw ConflictError("The new flight has already departed.");

        auto newAircraft = m_flightService->RequireAircraft(newFlight->aircraftType);
        auto newInstance = m_flights->GetOrCreateInstance(newFlight->id, newDate);
        if (newInstance.status == FlightInstanceStatus::Cancelled)
            throw ConflictError("The new flight is cancelled on that date.");

        std::vector<Reservation> active;
        for (const auto& r : m_reservations->FindReservationsByBooking(bookingId))
            if (IsActive(r.status)) active.push_back(r);

        std::set<int64_t> alreadyOnFlight;
        for (const auto& r : m_reservations->FindActiveReservationsByInstance(newInstance.id))
            alreadyOnFlight.insert(r.customerId);

        auto seats = SeatLayoutService::EnumerateSeats(newAircraft);
        std::vector<bool> occupied(seats.size(), false);
        for (int idx : m_reservations->FindTakenSeats(newInstance.id))
            if (idx >= 0 && idx < static_cast<int>(occupied.size())) occupied[idx] = true;

        int64_t oldTotal = 0, newTotal = 0;
        for (int c = 0; c < kSeatClassCount; ++c)
        {
            SeatClass seatClass = static_cast<SeatClass>(c);
            std::vector<Reservation*> group;
            for (auto& r : active)
                if (r.seatClass == seatClass) group.push_back(&r);
            if (group.empty()) continue;
            if (SeatLayoutService::SeatCount(newAircraft, seatClass) == 0)
                throw ConflictError("The new flight has no " + ToString(seatClass) + " cabin.");

            auto newSeats = AutoAssignSeats(newAircraft, seatClass, occupied, static_cast<int>(group.size()));
            int64_t fare = m_pricing->FareFor(*newFlight, seatClass, newDate);
            for (size_t i = 0; i < group.size(); ++i)
            {
                Reservation& r = *group[i];
                if (alreadyOnFlight.count(r.customerId))
                    throw ConflictError("A passenger in this booking already has a seat on the new flight.");
                occupied[newSeats[i]] = true;
                oldTotal += r.priceCents;
                r.reservedFlightId = newInstance.id;
                r.seatIndex = newSeats[i];
                r.priceCents = fare;
                newTotal += fare;
                m_reservations->UpdateReservation(r);
            }
        }

        if (booking.status == BookingStatus::Confirmed)
        {
            if (newTotal > oldTotal) RecordAdjustment(bookingId, PaymentType::Charge, newTotal - oldTotal);
            else                     RecordAdjustment(bookingId, PaymentType::Refund, oldTotal - newTotal);
        }
        tx.Commit();
    }
    catch (const SqliteError& e)
    {
        if (e.IsConstraint()) throw ConflictError("Seats on the new flight just changed. Please try again.");
        throw;
    }
    auto lock = m_db->Lock();
    return LoadDetails(*m_reservations->FindBookingById(bookingId));
}

PassengerManifest BookingService::GetPassengerManifest(int64_t flightId, int32_t date)
{
    m_session->RequireStaff();
    m_flightService->ReleaseExpiredHolds();
    auto lock = m_db->Lock();
    auto flight = m_flights->FindById(flightId);
    if (!flight) throw NotFoundError("Flight not found.");

    PassengerManifest manifest;
    manifest.flight = m_flightService->BuildSummary(*flight, date);
    auto instance = m_flights->FindInstance(flightId, date);
    if (!instance) return manifest;

    auto aircraft = m_flightService->RequireAircraft(flight->aircraftType);
    for (const auto& r : m_reservations->FindActiveReservationsByInstance(instance->id))
    {
        ManifestEntry e;
        e.reservationId = r.id;
        if (auto b = m_reservations->FindBookingById(r.bookingId)) e.confirmationCode = b->confirmationCode;
        if (auto c = m_customers->FindById(r.customerId)) e.passenger = *c;
        e.seatLabel = SeatLayoutService::Label(aircraft, r.seatIndex);
        e.seatClass = r.seatClass;
        e.status = r.status;
        manifest.passengers.push_back(std::move(e));
    }
    return manifest;
}

int BookingService::CancelFlightDate(int64_t flightId, int32_t date)
{
    m_session->RequireAdmin();
    DatabaseManager::Transaction tx(*m_db);
    m_reservations->ExpireStaleHolds(m_clock->NowUnix());
    auto flight = m_flights->FindById(flightId);
    if (!flight) throw NotFoundError("Flight not found.");
    if (!DateUtil::IsValid(date) || !flight->OperatesOn(date))
        throw ValidationError("This flight does not operate on " + DateUtil::Format(date) + ".");
    if (m_flightService->HasDeparted(*flight, date))
        throw ConflictError("This flight has already departed.");

    auto instance = m_flights->GetOrCreateInstance(flightId, date);
    if (instance.status == FlightInstanceStatus::Cancelled)
        throw ConflictError("This flight is already cancelled on that date.");
    m_flights->SetInstanceStatus(instance.id, FlightInstanceStatus::Cancelled);

    int cancelled = 0;
    std::set<int64_t> bookingIds;
    for (auto r : m_reservations->FindActiveReservationsByInstance(instance.id))
    {
        r.status = ReservationStatus::Cancelled;
        m_reservations->UpdateReservation(r);
        bookingIds.insert(r.bookingId);
        ++cancelled;
    }
    for (int64_t id : bookingIds)
    {
        m_reservations->UpdateBookingStatus(id, BookingStatus::Cancelled);
        RecordAdjustment(id, PaymentType::Refund, NetPaid(id));
    }
    tx.Commit();
    return cancelled;
}

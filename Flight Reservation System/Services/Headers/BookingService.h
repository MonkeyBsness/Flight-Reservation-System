#pragma once

#include "../../Models/Flight.h"
#include "../../Models/Reservation.h"
#include "../../Models/Customer.h"

class BookingService
{
public:
    BookingService();
    
    int CreateBooking(Flight& flight, Customer& customer);
};
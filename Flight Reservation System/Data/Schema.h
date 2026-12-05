#pragma once

inline constexpr const char* kSchemaSql = R"sql(
CREATE TABLE IF NOT EXISTS Flights (
    id             INTEGER PRIMARY KEY AUTOINCREMENT,
    code
    from_airport   INTEGER NOT NULL,
    to_airport     INTEGER NOT NULL,
    airline        INTEGER NOT NULL,
    departure_date INTEGER NOT NULL,        -- 例如 20261201
    departure_time
    flight_time
    seats          INTEGER NOT NULL DEFAULT 0
    airplane_type
);

CREATE TABLE IF NOT EXISTS Reserved_Flights(
    flight_id
    departure_date
    seats_taken
);

CREATE TABLE IF NOT EXISTS Users (
    id
    username
    password_hash
    salt
    type
    self_customer
);

CREATE TABLE IF NOT EXISTS Customers (
    id
    first_name
    last_name
    email
    phone_number
    seat_class
                 
);

CREATE TABLE IF NOT EXISTS Reservations (
    id
    customer_id
    flight_id
    status
);

CREATE TABLE IF NOT EXISTS Payments (
    id
    reservation_id
    amount
    status


);

CREATE TABLE IF NOT EXISTS User_Reservation_Book (
    user_id
    reservation_id
);

CREATE TABLE IF NOT EXISTS User_Customer_Save (
    user_id
    Customer_id
);

CREATE TABLE IF NOT EXISTS Airport_City_Locate (
    airport_code
    city
);

)sql";
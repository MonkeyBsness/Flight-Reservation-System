#pragma once

inline constexpr int kSchemaVersion = 2;

inline constexpr const char* kSchemaSql = R"sql(
CREATE TABLE IF NOT EXISTS Airports (
    code            TEXT PRIMARY KEY CHECK (length(code) = 3),
    name            TEXT NOT NULL,
    city            TEXT NOT NULL,
    country         TEXT NOT NULL,
    utc_offset_min  INTEGER NOT NULL DEFAULT 0
);
CREATE INDEX IF NOT EXISTS idx_airports_city ON Airports(city);

CREATE TABLE IF NOT EXISTS Airlines (
    code  TEXT PRIMARY KEY CHECK (length(code) = 2),
    name  TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS Aircraft_Types (
    code  TEXT PRIMARY KEY,
    name  TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS Cabin_Sections (
    aircraft_type  TEXT NOT NULL REFERENCES Aircraft_Types(code) ON DELETE CASCADE ON UPDATE CASCADE,
    seat_class     INTEGER NOT NULL,
    first_row      INTEGER NOT NULL CHECK (first_row >= 1),
    last_row       INTEGER NOT NULL,
    seat_layout    TEXT NOT NULL,
    PRIMARY KEY (aircraft_type, first_row),
    CHECK (last_row >= first_row)
);

CREATE TABLE IF NOT EXISTS Flights (
    id               INTEGER PRIMARY KEY AUTOINCREMENT,
    flight_number    TEXT NOT NULL,
    airline          TEXT NOT NULL REFERENCES Airlines(code) ON UPDATE CASCADE,
    from_airport     TEXT NOT NULL REFERENCES Airports(code) ON UPDATE CASCADE,
    to_airport       TEXT NOT NULL REFERENCES Airports(code) ON UPDATE CASCADE,
    departure_time   INTEGER NOT NULL CHECK (departure_time BETWEEN 0 AND 1439),
    duration_min     INTEGER NOT NULL CHECK (duration_min > 0),
    days_of_week     INTEGER NOT NULL CHECK (days_of_week BETWEEN 1 AND 127),
    aircraft_type    TEXT NOT NULL REFERENCES Aircraft_Types(code) ON UPDATE CASCADE,
    base_fare_cents  INTEGER NOT NULL CHECK (base_fare_cents >= 0),
    valid_from       INTEGER NOT NULL,
    valid_to         INTEGER,
    is_active        INTEGER NOT NULL DEFAULT 1,
    CHECK (from_airport <> to_airport),
    CHECK (valid_to IS NULL OR valid_to >= valid_from)
);
CREATE INDEX IF NOT EXISTS idx_flights_route ON Flights(from_airport, to_airport);
CREATE INDEX IF NOT EXISTS idx_flights_number ON Flights(flight_number);

CREATE TABLE IF NOT EXISTS Reserved_Flights (
    id              INTEGER PRIMARY KEY AUTOINCREMENT,
    flight_id       INTEGER NOT NULL REFERENCES Flights(id),
    departure_date  INTEGER NOT NULL,
    status          INTEGER NOT NULL DEFAULT 0,
    UNIQUE (flight_id, departure_date)
);

CREATE TABLE IF NOT EXISTS Customers (
    id             INTEGER PRIMARY KEY AUTOINCREMENT,
    first_name     TEXT NOT NULL,
    last_name      TEXT NOT NULL,
    email          TEXT NOT NULL DEFAULT '',
    phone_number   TEXT NOT NULL DEFAULT '',
    date_of_birth  INTEGER,
    created_at     INTEGER NOT NULL,
    created_by     INTEGER REFERENCES Users(id)
);
CREATE INDEX IF NOT EXISTS idx_customers_name ON Customers(last_name, first_name);

CREATE TABLE IF NOT EXISTS Users (
    id             INTEGER PRIMARY KEY AUTOINCREMENT,
    username       TEXT NOT NULL UNIQUE COLLATE NOCASE,
    password_hash  TEXT NOT NULL,
    salt           TEXT NOT NULL,
    role           INTEGER NOT NULL DEFAULT 0,
    self_customer  INTEGER NOT NULL REFERENCES Customers(id),
    is_active      INTEGER NOT NULL DEFAULT 1,
    created_at     INTEGER NOT NULL
);

CREATE TABLE IF NOT EXISTS User_Customer_Save (
    user_id      INTEGER NOT NULL REFERENCES Users(id) ON DELETE CASCADE,
    customer_id  INTEGER NOT NULL REFERENCES Customers(id) ON DELETE CASCADE,
    PRIMARY KEY (user_id, customer_id)
);

CREATE TABLE IF NOT EXISTS Bookings (
    id                 INTEGER PRIMARY KEY AUTOINCREMENT,
    confirmation_code  TEXT NOT NULL UNIQUE,
    user_id            INTEGER NOT NULL REFERENCES Users(id),
    status             INTEGER NOT NULL,
    created_at         INTEGER NOT NULL,
    hold_expires_at    INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS idx_bookings_user ON Bookings(user_id);

CREATE TABLE IF NOT EXISTS Reservations (
    id                  INTEGER PRIMARY KEY AUTOINCREMENT,
    booking_id          INTEGER NOT NULL REFERENCES Bookings(id) ON DELETE CASCADE,
    customer_id         INTEGER NOT NULL REFERENCES Customers(id),
    reserved_flight_id  INTEGER NOT NULL REFERENCES Reserved_Flights(id),
    seat_class          INTEGER NOT NULL,
    seat_index          INTEGER NOT NULL CHECK (seat_index >= 0),
    price_cents         INTEGER NOT NULL,
    status              INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS idx_reservations_booking  ON Reservations(booking_id);
CREATE INDEX IF NOT EXISTS idx_reservations_customer ON Reservations(customer_id);
CREATE UNIQUE INDEX IF NOT EXISTS ux_reservations_seat
    ON Reservations(reserved_flight_id, seat_index) WHERE status IN (0, 1);
CREATE UNIQUE INDEX IF NOT EXISTS ux_reservations_passenger
    ON Reservations(reserved_flight_id, customer_id) WHERE status IN (0, 1);

CREATE TABLE IF NOT EXISTS Payments (
    id            INTEGER PRIMARY KEY AUTOINCREMENT,
    booking_id    INTEGER NOT NULL REFERENCES Bookings(id) ON DELETE CASCADE,
    type          INTEGER NOT NULL,
    method        INTEGER NOT NULL,
    amount_cents  INTEGER NOT NULL CHECK (amount_cents >= 0),
    card_holder   TEXT NOT NULL DEFAULT '',
    card_last4    TEXT NOT NULL DEFAULT '',
    status        INTEGER NOT NULL,
    created_at    INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS idx_payments_booking ON Payments(booking_id);

CREATE TABLE IF NOT EXISTS Promotions (
    id                INTEGER PRIMARY KEY AUTOINCREMENT,
    title             TEXT NOT NULL,
    description       TEXT NOT NULL,
    discount_percent  INTEGER NOT NULL DEFAULT 0 CHECK (discount_percent BETWEEN 0 AND 100),
    is_active         INTEGER NOT NULL DEFAULT 1
);

CREATE TABLE IF NOT EXISTS Support_Messages (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id     INTEGER NOT NULL REFERENCES Users(id),
    booking_id  INTEGER REFERENCES Bookings(id) ON DELETE SET NULL,
    body        TEXT NOT NULL,
    status      INTEGER NOT NULL DEFAULT 0,
    reply       TEXT NOT NULL DEFAULT '',
    replied_by  INTEGER REFERENCES Users(id),
    created_at  INTEGER NOT NULL,
    replied_at  INTEGER
);
CREATE INDEX IF NOT EXISTS idx_support_user ON Support_Messages(user_id);

CREATE TABLE IF NOT EXISTS Promotion_Log (
    year_month    INTEGER PRIMARY KEY,
    promotion_id  INTEGER NOT NULL REFERENCES Promotions(id) ON DELETE CASCADE,
    shown         INTEGER NOT NULL DEFAULT 0
);
)sql";

inline constexpr const char* kMigrationV2Sql = R"sql(
ALTER TABLE Customers ADD COLUMN created_by INTEGER REFERENCES Users(id);
CREATE TABLE IF NOT EXISTS Support_Messages (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id     INTEGER NOT NULL REFERENCES Users(id),
    booking_id  INTEGER REFERENCES Bookings(id) ON DELETE SET NULL,
    body        TEXT NOT NULL,
    status      INTEGER NOT NULL DEFAULT 0,
    reply       TEXT NOT NULL DEFAULT '',
    replied_by  INTEGER REFERENCES Users(id),
    created_at  INTEGER NOT NULL,
    replied_at  INTEGER
);
CREATE INDEX IF NOT EXISTS idx_support_user ON Support_Messages(user_id);
)sql";

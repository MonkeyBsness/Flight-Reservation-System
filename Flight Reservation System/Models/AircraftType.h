#pragma once

#include "Enums.h"

#include <string>
#include <vector>

// Contiguous row range and seat layout (e.g. "ABC-DEF") for one cabin class.
class CabinSection
{
public:
    SeatClass   seatClass = SeatClass::Economy;
    int         firstRow = 1;
    int         lastRow = 1;
    std::string seatLayout;

    int RowCount() const { return lastRow - firstRow + 1; }

    // Returns seat column letters with aisle markers ('-') removed.
    std::string SeatLetters() const
    {
        std::string letters;
        for (char c : seatLayout)
            if (c != '-') letters += c;
        return letters;
    }

    int SeatsPerRow() const { return static_cast<int>(SeatLetters().size()); }
    int SeatCount() const   { return RowCount() * SeatsPerRow(); }
};

// Aircraft model definition and its cabin layout sections.
class AircraftType
{
public:
    std::string               code;
    std::string               name;
    std::vector<CabinSection> cabins;
};

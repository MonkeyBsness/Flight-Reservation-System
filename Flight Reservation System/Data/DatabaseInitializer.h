#pragma once

#include "../Common/Clock.h"
#include "DatabaseManager.h"

// Creates/migrates the SQLite schema and seeds initial demo data on first launch.
class DatabaseInitializer
{
public:
    static void Initialize(DatabaseManager& db, const IClock& clock, bool seedSampleData = true);

    static void SeedSampleData(DatabaseManager& db, const IClock& clock);

    static int CurrentVersion(DatabaseManager& db);
};

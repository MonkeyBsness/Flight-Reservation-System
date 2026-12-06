#pragma once

#include "../sqlite/sqlite3.h"
#include <cstdint>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>

class SqliteError : public std::runtime_error
{
public:
    SqliteError(const std::string& msg, int extendedCode = SQLITE_ERROR)
        : std::runtime_error(msg), m_code(extendedCode) {}

    int  ExtendedCode() const noexcept { return m_code; }
    bool IsConstraint() const noexcept { return (m_code & 0xFF) == SQLITE_CONSTRAINT; }
    bool IsUniqueViolation() const noexcept
    {
        return m_code == SQLITE_CONSTRAINT_UNIQUE || m_code == SQLITE_CONSTRAINT_PRIMARYKEY;
    }

private:
    int m_code;
};

// RAII wrapper around sqlite3_stmt for parameter binding and row reading.
class Statement
{
public:
    Statement(sqlite3* db, const char* sql)
    {
        if (sqlite3_prepare_v2(db, sql, -1, &m_stmt, nullptr) != SQLITE_OK)
            throw SqliteError(sqlite3_errmsg(db), sqlite3_extended_errcode(db));
    }
    ~Statement() { if (m_stmt) sqlite3_finalize(m_stmt); }

    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    Statement(Statement&& other) noexcept : m_stmt(other.m_stmt) { other.m_stmt = nullptr; }

    void BindInt(int idx, int64_t v)        { sqlite3_bind_int64(m_stmt, idx, v); }
    void BindDouble(int idx, double v)      { sqlite3_bind_double(m_stmt, idx, v); }
    void BindText(int idx, const std::string& v)
    {
        sqlite3_bind_text(m_stmt, idx, v.c_str(), (int)v.size(), SQLITE_TRANSIENT);
    }
    void BindNull(int idx)                  { sqlite3_bind_null(m_stmt, idx); }

    template <typename T>
    void BindOptionalInt(int idx, const std::optional<T>& v)
    {
        if (v) BindInt(idx, static_cast<int64_t>(*v)); else BindNull(idx);
    }
    void BindOptionalText(int idx, const std::optional<std::string>& v)
    {
        if (v) BindText(idx, *v); else BindNull(idx);
    }

    bool Step()
    {
        int rc = sqlite3_step(m_stmt);
        if (rc == SQLITE_ROW)  return true;
        if (rc == SQLITE_DONE) return false;
        sqlite3* db = sqlite3_db_handle(m_stmt);
        throw SqliteError(sqlite3_errmsg(db), sqlite3_extended_errcode(db));
    }

    void Reset()
    {
        sqlite3_reset(m_stmt);
        sqlite3_clear_bindings(m_stmt);
    }

    int64_t GetInt(int col)    { return sqlite3_column_int64(m_stmt, col); }
    double  GetDouble(int col) { return sqlite3_column_double(m_stmt, col); }
    bool    IsNull(int col)    { return sqlite3_column_type(m_stmt, col) == SQLITE_NULL; }
    std::string GetText(int col)
    {
        const unsigned char* t = sqlite3_column_text(m_stmt, col);
        return t ? reinterpret_cast<const char*>(t) : std::string();
    }
    std::optional<int64_t> GetOptionalInt(int col)
    {
        if (IsNull(col)) return std::nullopt;
        return GetInt(col);
    }

private:
    sqlite3_stmt* m_stmt = nullptr;
};

// Thread-safe SQLite connection manager with WAL mode, foreign keys, and nested transactions.
class DatabaseManager
{
public:
    explicit DatabaseManager(const std::string& path)
    {
        int rc = sqlite3_open_v2(path.c_str(), &m_db,
                                 SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX, nullptr);
        if (rc != SQLITE_OK)
        {
            std::string msg = sqlite3_errmsg(m_db);
            sqlite3_close_v2(m_db);
            throw SqliteError("Failed to open database: " + msg, rc);
        }
        sqlite3_busy_timeout(m_db, 3000);
        Exec("PRAGMA foreign_keys = ON;");
        if (path != ":memory:")
            Exec("PRAGMA journal_mode = WAL;");
    }
    ~DatabaseManager() { if (m_db) sqlite3_close_v2(m_db); }

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    void Exec(const char* sql)
    {
        char* err = nullptr;
        if (sqlite3_exec(m_db, sql, nullptr, nullptr, &err) != SQLITE_OK)
        {
            std::string msg = err ? err : "Unknown error";
            sqlite3_free(err);
            throw SqliteError(msg, sqlite3_extended_errcode(m_db));
        }
    }

    Statement Prepare(const char* sql) { return Statement(m_db, sql); }

    int64_t LastInsertRowId() const { return sqlite3_last_insert_rowid(m_db); }
    int     Changes() const         { return sqlite3_changes(m_db); }
    sqlite3* Handle() const         { return m_db; }

    std::unique_lock<std::recursive_mutex> Lock() { return std::unique_lock<std::recursive_mutex>(m_mutex); }

    // RAII transaction guard; commits explicitly or rolls back automatically on scope exit.
    class Transaction
    {
    public:
        explicit Transaction(DatabaseManager& db) : m_db(db), m_lock(db.m_mutex)
        {
            if (m_db.m_txDepth++ == 0)
            {
                try { m_db.Exec("BEGIN IMMEDIATE;"); }
                catch (...) { --m_db.m_txDepth; throw; }
                m_outermost = true;
            }
        }
        ~Transaction()
        {
            if (!m_done)
            {
                if (m_outermost)
                {
                    try { m_db.Exec("ROLLBACK;"); } catch (...) {}
                }
                --m_db.m_txDepth;
            }
        }
        void Commit()
        {
            if (m_done) return;
            if (m_outermost) m_db.Exec("COMMIT;");
            --m_db.m_txDepth;
            m_done = true;
        }

        Transaction(const Transaction&) = delete;
        Transaction& operator=(const Transaction&) = delete;

    private:
        DatabaseManager& m_db;
        std::unique_lock<std::recursive_mutex> m_lock;
        bool m_outermost = false;
        bool m_done = false;
    };

private:
    sqlite3* m_db = nullptr;
    std::recursive_mutex m_mutex;
    int m_txDepth = 0;
};

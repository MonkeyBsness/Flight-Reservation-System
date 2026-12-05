#pragma once

#include "sqlite3.h"
#include <cstdint>
#include <stdexcept>
#include <string>

class SqliteError : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

class Statement
{
public:
    Statement(sqlite3* db, const char* sql)
    {
        if (sqlite3_prepare_v2(db, sql, -1, &m_stmt, nullptr) != SQLITE_OK)
            throw SqliteError(sqlite3_errmsg(db));
    }
    ~Statement() { if (m_stmt) sqlite3_finalize(m_stmt); }

    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    // 绑定参数（下标从 1 开始）。这里用不同名字，避免 int 同时匹配多个重载而产生歧义
    void BindInt(int idx, int64_t v)        { sqlite3_bind_int64(m_stmt, idx, v); }
    void BindDouble(int idx, double v)      { sqlite3_bind_double(m_stmt, idx, v); }
    void BindText(int idx, const std::string& v)
    {
        sqlite3_bind_text(m_stmt, idx, v.c_str(), (int)v.size(), SQLITE_TRANSIENT);
    }
    void BindNull(int idx)                  { sqlite3_bind_null(m_stmt, idx); }

    // 执行一步：读到一行返回 true；结束返回 false；出错抛异常
    bool Step()
    {
        int rc = sqlite3_step(m_stmt);
        if (rc == SQLITE_ROW)  return true;
        if (rc == SQLITE_DONE) return false;
        throw SqliteError(sqlite3_errmsg(sqlite3_db_handle(m_stmt)));
    }

    // 读取列（下标从 0 开始）
    int64_t GetInt(int col)    { return sqlite3_column_int64(m_stmt, col); }
    double  GetDouble(int col) { return sqlite3_column_double(m_stmt, col); }
    bool    IsNull(int col)    { return sqlite3_column_type(m_stmt, col) == SQLITE_NULL; }
    std::string GetText(int col)
    {
        const unsigned char* t = sqlite3_column_text(m_stmt, col);
        return t ? reinterpret_cast<const char*>(t) : std::string();
    }

private:
    sqlite3_stmt* m_stmt = nullptr;
};

class DatabaseManager
{
public:
    explicit DatabaseManager(const std::string& path)
    {
        int rc = sqlite3_open_v2(path.c_str(), &m_db,
                                 SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
        if (rc != SQLITE_OK)
        {
            std::string msg = sqlite3_errmsg(m_db);
            sqlite3_close_v2(m_db);          // 打开失败也要关闭句柄
            throw SqliteError("打开数据库失败: " + msg);
        }
        Exec("PRAGMA foreign_keys = ON;");   // 外键默认关闭，每个连接都要开启
        Exec("PRAGMA journal_mode = WAL;");  // 写前日志，读写性能更好
    }
    ~DatabaseManager() { if (m_db) sqlite3_close_v2(m_db); }

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    // 执行没有返回结果的 SQL，可以包含多条语句
    void Exec(const char* sql)
    {
        char* err = nullptr;
        if (sqlite3_exec(m_db, sql, nullptr, nullptr, &err) != SQLITE_OK)
        {
            std::string msg = err ? err : "Unknown error";
            sqlite3_free(err);
            throw SqliteError(msg);
        }
    }

    Statement Prepare(const char* sql) { return Statement(m_db, sql); }

    int64_t LastInsertRowId() const { return sqlite3_last_insert_rowid(m_db); }
    int     Changes() const         { return sqlite3_changes(m_db); }
    sqlite3* Handle() const         { return m_db; }

private:
    sqlite3* m_db = nullptr;

};
#pragma once

#include <stdexcept>
#include <string>

enum class ErrorCode
{
    Validation,
    NotFound,
    Conflict,
    Unauthorized,
    Forbidden,
    PaymentDeclined,
    Internal
};

// Base domain exception carrying a structured ErrorCode for UI error handling.
class AppError : public std::runtime_error
{
public:
    AppError(ErrorCode code, const std::string& message)
        : std::runtime_error(message), m_code(code) {}

    ErrorCode Code() const noexcept { return m_code; }

private:
    ErrorCode m_code;
};

class ValidationError : public AppError
{
public:
    explicit ValidationError(const std::string& m) : AppError(ErrorCode::Validation, m) {}
};

class NotFoundError : public AppError
{
public:
    explicit NotFoundError(const std::string& m) : AppError(ErrorCode::NotFound, m) {}
};

class ConflictError : public AppError
{
public:
    explicit ConflictError(const std::string& m) : AppError(ErrorCode::Conflict, m) {}
};

class UnauthorizedError : public AppError
{
public:
    explicit UnauthorizedError(const std::string& m) : AppError(ErrorCode::Unauthorized, m) {}
};

class ForbiddenError : public AppError
{
public:
    explicit ForbiddenError(const std::string& m) : AppError(ErrorCode::Forbidden, m) {}
};

class PaymentDeclinedError : public AppError
{
public:
    explicit PaymentDeclinedError(const std::string& m) : AppError(ErrorCode::PaymentDeclined, m) {}
};

#pragma once
#include "warehouse/exceptions/ErrorCode.hpp"
#include <stdexcept>
#include <string>

namespace warehouse::exceptions
{
// runtime_error владеет полным текстом; контекст хранится в полях наследников.
class AppException : public std::runtime_error
{
private:
    int code_;
    char message_[SVEZHESKLAD_ERROR_MESSAGE_SIZE]{};

public:
    AppException(int code, const std::string& message);
    int get_code() const noexcept;
    const char* get_short_message() const noexcept;
};
} // namespace warehouse::exceptions

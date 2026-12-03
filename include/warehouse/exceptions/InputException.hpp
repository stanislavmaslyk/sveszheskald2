#pragma once
#include "warehouse/exceptions/AppException.hpp"

namespace warehouse::exceptions
{
class InputException final : public AppException
{
    std::string field_;

public:
    InputException(int code, const std::string& message, std::string field = {});
    const std::string& get_field() const noexcept;
};

// По умолчанию — нарушение предметного правила. Парсеры задают более точный код.
inline void require(bool condition, const char* message, int code = BusinessRule)
{
    if (!condition)
    {
        throw InputException(code, message);
    }
}
} // namespace warehouse::exceptions

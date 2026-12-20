#pragma once
#include "warehouse/exceptions/AppException.hpp"

namespace warehouse::exceptions
{
class InputException final : public AppException
{
private:
    std::string field_;

public:
    InputException(int code, const std::string& message, std::string field = {});
    const std::string& get_field() const noexcept;
    void print(std::ostream& out) const override;
};

// По умолчанию — нарушение правила учёта; для ошибок ввода указывается отдельный код.
void require(bool condition, const char* message, int code = BusinessRule);
} // namespace warehouse::exceptions

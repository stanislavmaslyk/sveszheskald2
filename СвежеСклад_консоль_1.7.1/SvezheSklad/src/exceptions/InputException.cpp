#include "warehouse/exceptions/InputException.hpp"
#include <utility>

namespace warehouse::exceptions
{
InputException::InputException(int code, const std::string& message, std::string field)
    : AppException(code, message), field_(std::move(field))
{
}

const std::string& InputException::get_field() const noexcept
{
    return field_;
}

void require(bool condition, const char* message, int code)
{
    if (!condition)
    {
        throw InputException(code, message);
    }
}

void InputException::print(std::ostream& out) const
{
    AppException::print(out);
    if (!field_.empty())
    {
        out << "\n    Поле: " << field_;
    }
}
} // namespace warehouse::exceptions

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
} // namespace warehouse::exceptions

#include "warehouse/validation/NumberParser.hpp"
#include "warehouse/exceptions/InputException.hpp"
#include <charconv>
#include <cmath>

namespace warehouse::validation
{
namespace
{
template <class T> T parse(std::string_view text, T minimum, T maximum)
{
    using namespace exceptions;
    require(minimum <= maximum, "Неверные границы числового поля", InvalidArgument);
    require(!text.empty(), "Введите число", InvalidNumber);
    T value{};
    // from_chars не зависит от локали; проверка end ниже запрещает принять только начало строки.
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    require(error != std::errc::result_out_of_range, "Число не помещается в числовой тип", NumberOutOfRange);
    require(!text.empty() && error == std::errc{} && end == text.data() + text.size() && std::isfinite(value),
            "Введите число целиком, без пробелов, лишних символов, NaN или Inf", InvalidNumber);
    require(value >= minimum && value <= maximum, "Число вне допустимого диапазона", NumberOutOfRange);
    return value;
}
} // namespace

long long parse_integer(std::string_view text, long long minimum, long long maximum)
{
    return parse(text, minimum, maximum);
}

double parse_real(std::string_view text, double minimum, double maximum)
{
    exceptions::require(std::isfinite(minimum) && std::isfinite(maximum), "Границы должны быть конечными",
                        exceptions::InvalidArgument);
    return parse(text, minimum, maximum);
}
} // namespace warehouse::validation

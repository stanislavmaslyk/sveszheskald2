#include "warehouse/validation/NumberInput.hpp"
#include "warehouse/validation/NumberParser.hpp"
#include <cmath>

namespace warehouse::validation
{
namespace
{
template <class T, class Parse>
std::optional<T> read(const NextLine& next, const ReportInputError& report, T minimum, T maximum, Parse parse)
{
    exceptions::require(bool(next) && bool(report) && std::isfinite(minimum) && std::isfinite(maximum) &&
                            minimum <= maximum,
                        "Неверные параметры повторного ввода", exceptions::InvalidArgument);
    // Повторяем лишь ошибки разбора. Ошибка самого источника строки не должна превращаться в вечный повтор.
    while (const auto line = next())
    {
        try
        {
            return parse(*line, minimum, maximum);
        }
        catch (const exceptions::InputException& error)
        {
            report(error);
        }
    }
    return std::nullopt;
}
} // namespace

std::optional<long long> read_integer(const NextLine& next, const ReportInputError& report, long long minimum,
                                      long long maximum)
{
    return read(next, report, minimum, maximum, parse_integer);
}

std::optional<double> read_real(const NextLine& next, const ReportInputError& report, double minimum,
                                double maximum)
{
    return read(next, report, minimum, maximum, parse_real);
}
} // namespace warehouse::validation

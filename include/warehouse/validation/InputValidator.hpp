#pragma once
#include "warehouse/exceptions/InputException.hpp"
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace warehouse::validation
{
using NextLine = std::function<std::optional<std::string>()>;
using ReportInputError = std::function<void(const exceptions::InputException&)>;

// Не читает cin и не печатает: источник строк и обработчик ошибок передаются извне.
class InputValidator
{
public:
    static long long parse_integer(std::string_view text, long long minimum, long long maximum);
    static double parse_real(std::string_view text, double minimum, double maximum);
    static void validate_text(std::string_view value, std::size_t maximum, bool allow_empty = false);
    static void validate_identifier(std::string_view value);
    static void validate_surname(std::string_view value);
    static std::optional<long long> read_integer(const NextLine& next, const ReportInputError& report,
                                                 long long minimum, long long maximum);
    static std::optional<double> read_real(const NextLine& next, const ReportInputError& report,
                                           double minimum, double maximum);
};
} // namespace warehouse::validation

#pragma once
#include <string_view>

namespace warehouse::validation
{
// Полное преобразование строки; пробелы, хвосты, NaN/Inf и переполнение — ошибки.
long long parse_integer(std::string_view text, long long minimum, long long maximum);
double parse_real(std::string_view text, double minimum, double maximum);
} // namespace warehouse::validation

#pragma once
#include "warehouse/exceptions/InputException.hpp"
#include <functional>
#include <optional>
#include <string>

namespace warehouse::validation
{
// Источник не привязан к конкретному потоку или интерфейсу: возвращает строку либо nullopt при отмене/EOF.
// Получатель ошибки может показать сообщение в GUI, записать его в поток и т.п.
using NextLine = std::function<std::optional<std::string>()>;
using ReportInputError = std::function<void(const exceptions::InputException&)>;
std::optional<long long> read_integer(const NextLine& next, const ReportInputError& report, long long minimum,
                                      long long maximum);
std::optional<double> read_real(const NextLine& next, const ReportInputError& report, double minimum,
                                double maximum);
} // namespace warehouse::validation

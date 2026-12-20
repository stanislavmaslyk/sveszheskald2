#pragma once
#include "warehouse/core/State.hpp"
#include "warehouse/exceptions/InputException.hpp"

namespace warehouse
{
using exceptions::require;
// Убирает двоичную погрешность арифметики уже проверенных количеств.
double round_quantity(double value);
void validate_amount(double value, core::UnitOfMeasure unit, bool allow_zero = false);
void validate_state(const State& state);
core::ProductRecord make_stock_record(const core::ProductRecord& record, const Stock& stock,
                                      core::Date today);
bool is_product_in_use(const State& state, const std::string& sku);
std::string generate_id(State& state);
} // namespace warehouse

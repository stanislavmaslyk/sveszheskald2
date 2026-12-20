#pragma once
#include "warehouse/core/GroceryTypes.hpp"
#include "warehouse/validation/InputValidator.hpp"

namespace warehouse::console
{
// Формы цены/количества используют общие правила товаров, не дублируя формулы.
std::string readArticle(validation::InputValidator& input, const std::string& prompt);
double readPrice(validation::InputValidator& input, const std::string& prompt);
double readAmount(validation::InputValidator& input, const std::string& prompt, core::UnitOfMeasure unit,
                  bool zero, double initial);
} // namespace warehouse::console

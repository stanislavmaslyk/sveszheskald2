#pragma once
#include "warehouse/core/GroceryProduct.hpp"
#include <memory>

namespace warehouse::core
{
std::unique_ptr<GroceryProduct> make_product(const core::ProductRecord& record);
} // namespace warehouse::core

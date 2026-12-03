#pragma once
#include "warehouse/core/GroceryProduct.hpp"

namespace warehouse::core
{
class TemperatureControlledProduct : public GroceryProduct
{
protected:
    virtual double get_energy_tariff() const = 0;

public:
    using GroceryProduct::GroceryProduct;
    // Формула общая для охлаждения и заморозки; наследник меняет только тариф через виртуальный метод.
    double calculate_daily_storage_cost() const final;
};
} // namespace warehouse::core

#pragma once
#include "warehouse/core/GroceryProduct.hpp"

namespace warehouse::core
{
class TemperatureControlledProduct : public GroceryProduct
{
private:
    double max_temperature_c_;

protected:
    explicit TemperatureControlledProduct(const ProductRecord& record);
    virtual double get_energy_tariff() const = 0;

public:
    double get_max_temperature_c() const noexcept;
    // Общая формула хранения; конкретный температурный товар задаёт тариф.
    double calculate_daily_storage_cost() const final;
};
} // namespace warehouse::core

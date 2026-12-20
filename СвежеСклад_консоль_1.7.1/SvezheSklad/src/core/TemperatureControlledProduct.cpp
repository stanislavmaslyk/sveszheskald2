#include "warehouse/core/TemperatureControlledProduct.hpp"
#include "warehouse/exceptions/InputException.hpp"
#include <cmath>

namespace warehouse::core
{
TemperatureControlledProduct::TemperatureControlledProduct(const ProductRecord& record)
    : GroceryProduct(record), max_temperature_c_(record.max_temperature_c)
{
    exceptions::require(std::isfinite(max_temperature_c_) && max_temperature_c_ >= -273.15 &&
                            max_temperature_c_ <= 1000,
                        "Температура хранения: от −273,15 до 1000 °C");
}

double TemperatureControlledProduct::get_max_temperature_c() const noexcept
{
    return max_temperature_c_;
}

double TemperatureControlledProduct::calculate_daily_storage_cost() const
{
    return get_quantity() * get_energy_tariff();
}
} // namespace warehouse::core

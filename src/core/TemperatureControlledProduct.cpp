#include "warehouse/core/TemperatureControlledProduct.hpp"

namespace warehouse::core
{
double TemperatureControlledProduct::calculate_daily_storage_cost() const
{
    return data_.quantity * get_energy_tariff();
}
} // namespace warehouse::core

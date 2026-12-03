#include "warehouse/core/FrozenProduct.hpp"
#include "warehouse/exceptions/InputException.hpp"

#include <cmath>
#include <sstream>
#include <utility>

namespace warehouse::core
{
FrozenProduct::FrozenProduct(core::ProductRecord data) : TemperatureControlledProduct(std::move(data))
{
    exceptions::require(data_.storage_type == StorageTypeTag::Frozen &&
                            (data_.param1 >= -273.15 && data_.param1 <= 0 && data_.param2 >= 0 &&
                             data_.param2 <= 2147483647 && std::trunc(data_.param2) == data_.param2),
                        "Заморозка ≤ 0 °C; дефростация — целые неотрицательные минуты");
}

StorageZone FrozenProduct::get_storage_zone() const noexcept
{
    return StorageZone::Frozen;
}

std::string FrozenProduct::get_storage_conditions() const
{
    std::ostringstream out;
    out << "Заморозка: " << data_.param1 << " °C; дефростация: " << data_.param2 << " мин";
    return out.str();
}

double FrozenProduct::get_energy_tariff() const
{
    return 0.07;
}
} // namespace warehouse::core

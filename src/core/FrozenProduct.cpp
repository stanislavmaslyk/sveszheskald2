#include "warehouse/core/FrozenProduct.hpp"
#include "warehouse/exceptions/InputException.hpp"

#include <sstream>

namespace warehouse::core
{
FrozenProduct::FrozenProduct(const ProductRecord& record)
    : TemperatureControlledProduct(record), defrost_minutes_(record.defrost_minutes)
{
    exceptions::require(record.storage_type == StorageTypeTag::Frozen && get_max_temperature_c() <= 0 &&
                            defrost_minutes_ >= 0,
                        "Заморозка ≤ 0 °C; дефростация — целые неотрицательные минуты");
}

StorageZone FrozenProduct::get_storage_zone() const noexcept
{
    return StorageZone::Frozen;
}

std::string FrozenProduct::get_storage_conditions() const
{
    std::ostringstream out;
    out << "Заморозка: " << get_max_temperature_c() << " °C; дефростация: " << defrost_minutes_ << " мин";
    return out.str();
}

double FrozenProduct::get_energy_tariff() const
{
    return 0.07;
}
} // namespace warehouse::core

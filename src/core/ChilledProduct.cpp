#include "warehouse/core/ChilledProduct.hpp"
#include "warehouse/exceptions/InputException.hpp"

#include "warehouse/core/Money.hpp"

#include <cmath>
#include <sstream>

namespace warehouse::core
{
ChilledProduct::ChilledProduct(const ProductRecord& record)
    : TemperatureControlledProduct(record), min_temperature_c_(record.min_temperature_c),
      shrinkage_percent_(record.shrinkage_percent)
{
    exceptions::require(record.storage_type == StorageTypeTag::Chilled && std::isfinite(min_temperature_c_) &&
                            min_temperature_c_ >= -273.15 && min_temperature_c_ <= get_max_temperature_c() &&
                            std::isfinite(shrinkage_percent_) && shrinkage_percent_ >= 0 &&
                            shrinkage_percent_ <= 100,
                        "Проверьте температуры охлаждения и усушку [0..100]%");
}

StorageZone ChilledProduct::get_storage_zone() const noexcept
{
    return StorageZone::Chilled;
}

std::string ChilledProduct::get_storage_conditions() const
{
    std::ostringstream out;
    out << "Температура: " << min_temperature_c_ << "…" << get_max_temperature_c()
        << " °C; усушка: " << shrinkage_percent_ << "%";
    return out.str();
}

double ChilledProduct::get_energy_tariff() const
{
    return 0.04;
}

double ChilledProduct::calculate_conditioned_value() const
{
    return is_expired() ? 0
                        : Money::from_byn(static_cast<long double>(get_quantity()) * get_price_byn() *
                                          (1 - shrinkage_percent_ / 100))
                              .get_byn();
}
} // namespace warehouse::core

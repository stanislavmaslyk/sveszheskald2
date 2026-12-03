#include "warehouse/core/ChilledProduct.hpp"
#include "warehouse/exceptions/InputException.hpp"

#include "warehouse/core/Money.hpp"

#include <sstream>
#include <utility>

namespace warehouse::core
{
ChilledProduct::ChilledProduct(core::ProductRecord data) : TemperatureControlledProduct(std::move(data))
{
    exceptions::require(data_.storage_type == StorageTypeTag::Chilled &&
                            (data_.param1 >= -273.15 && data_.param2 <= 1000 &&
                             data_.param1 <= data_.param2 && data_.param3 >= 0 && data_.param3 <= 100),
                        "Проверьте температуры охлаждения и усушку [0..100]%");
}

StorageZone ChilledProduct::get_storage_zone() const noexcept
{
    return StorageZone::Chilled;
}

std::string ChilledProduct::get_storage_conditions() const
{
    std::ostringstream out;
    out << "Температура: " << data_.param1 << "…" << data_.param2 << " °C; усушка: " << data_.param3 << "%";
    return out.str();
}

double ChilledProduct::get_energy_tariff() const
{
    return 0.04;
}

double ChilledProduct::calculate_conditioned_value() const
{
    return is_expired() ? 0
                        : Money::from_byn(static_cast<long double>(data_.quantity) * data_.price_byn *
                                          (1 - data_.param3 / 100))
                              .get_byn();
}
} // namespace warehouse::core

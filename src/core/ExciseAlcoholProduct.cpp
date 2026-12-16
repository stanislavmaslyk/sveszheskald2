#include "warehouse/core/ExciseAlcoholProduct.hpp"
#include "warehouse/exceptions/InputException.hpp"
#include "warehouse/validation/InputValidator.hpp"

#include <cmath>
#include <sstream>

namespace warehouse::core
{
ExciseAlcoholProduct::ExciseAlcoholProduct(const ProductRecord& record)
    : GroceryProduct(record), strength_percent_(record.strength_percent),
      container_volume_l_(record.container_volume_l), excise_stamp_(record.excise_stamp)
{
    exceptions::require(record.storage_type == StorageTypeTag::ExciseAlcohol &&
                            std::isfinite(strength_percent_) && strength_percent_ >= 0 &&
                            strength_percent_ <= 100 && std::isfinite(container_volume_l_) &&
                            container_volume_l_ > 0,
                        "Крепость: [0..100]%; объём тары: больше нуля");
    validation::InputValidator::validate_text(excise_stamp_, 200, true);
}

StorageZone ExciseAlcoholProduct::get_storage_zone() const noexcept
{
    return StorageZone::ExciseAlcohol;
}

std::string ExciseAlcoholProduct::get_storage_conditions() const
{
    std::ostringstream out;
    out << "Крепость: " << strength_percent_ << "%; объём: " << container_volume_l_ << " л";
    return out.str();
}

bool ExciseAlcoholProduct::has_excise_stamp() const noexcept
{
    return excise_stamp_.find_first_not_of(" \t\r\n") != std::string::npos;
}

void ExciseAlcoholProduct::dispatch(double amount)
{
    exceptions::require(has_excise_stamp(), "Продажа алкоголя без акцизной марки запрещена");
    GroceryProduct::dispatch(amount);
}

bool ExciseAlcoholProduct::can_sell() const noexcept
{
    return GroceryProduct::can_sell() && has_excise_stamp();
}

double ExciseAlcoholProduct::calculate_conditioned_value() const
{
    return has_excise_stamp() ? GroceryProduct::calculate_conditioned_value() : 0;
}

double ExciseAlcoholProduct::calculate_daily_storage_cost() const
{
    return get_quantity() * 0.05;
}
} // namespace warehouse::core

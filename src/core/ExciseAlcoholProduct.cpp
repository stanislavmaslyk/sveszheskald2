#include "warehouse/core/ExciseAlcoholProduct.hpp"
#include "warehouse/exceptions/InputException.hpp"

#include <sstream>
#include <utility>

namespace warehouse::core
{
ExciseAlcoholProduct::ExciseAlcoholProduct(core::ProductRecord data) : GroceryProduct(std::move(data))
{
    exceptions::require(data_.storage_type == StorageTypeTag::ExciseAlcohol &&
                            (data_.param1 >= 0 && data_.param1 <= 100 && data_.param2 > 0),
                        "Крепость: [0..100]%; объём тары: больше нуля");
}

StorageZone ExciseAlcoholProduct::get_storage_zone() const noexcept
{
    return StorageZone::ExciseAlcohol;
}

std::string ExciseAlcoholProduct::get_storage_conditions() const
{
    std::ostringstream out;
    out << "Крепость: " << data_.param1 << "%; объём: " << data_.param2 << " л";
    return out.str();
}

bool ExciseAlcoholProduct::has_excise_stamp() const noexcept
{
    return data_.text_param.find_first_not_of(" \t\r\n") != std::string::npos;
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
    return data_.quantity * 0.05;
}
} // namespace warehouse::core

#include "warehouse/core/DryShelfProduct.hpp"

#include "warehouse/exceptions/InputException.hpp"
#include <cmath>
#include <sstream>

namespace warehouse::core
{
DryShelfProduct::DryShelfProduct(const ProductRecord& record)
    : GroceryProduct(record), max_humidity_percent_(record.max_humidity_percent),
      units_per_box_(record.units_per_box)
{
    exceptions::require(record.storage_type == StorageTypeTag::DryShelf &&
                            std::isfinite(max_humidity_percent_) && max_humidity_percent_ >= 0 &&
                            max_humidity_percent_ <= 100 && std::isfinite(units_per_box_) &&
                            units_per_box_ > 0,
                        "Влажность: [0..100]%; единиц в коробе: больше нуля");
}

StorageZone DryShelfProduct::get_storage_zone() const noexcept
{
    return StorageZone::DryShelf;
}

std::string DryShelfProduct::get_storage_conditions() const
{
    std::ostringstream out;
    out << "Влажность: " << max_humidity_percent_ << "%; фасовка: " << units_per_box_ << " ед./короб";
    return out.str();
}

} // namespace warehouse::core

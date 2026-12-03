#include "warehouse/core/DryShelfProduct.hpp"

#include "warehouse/exceptions/InputException.hpp"
#include <sstream>
#include <utility>

namespace warehouse::core
{
DryShelfProduct::DryShelfProduct(core::ProductRecord data) : GroceryProduct(std::move(data))
{
    exceptions::require(data_.storage_type == StorageTypeTag::DryShelf &&
                            (data_.param1 >= 0 && data_.param1 <= 100 && data_.param2 > 0),
                        "Влажность: [0..100]%; единиц в коробе: больше нуля");
}

StorageZone DryShelfProduct::get_storage_zone() const noexcept
{
    return StorageZone::DryShelf;
}

std::string DryShelfProduct::get_storage_conditions() const
{
    std::ostringstream out;
    out << "Влажность: " << data_.param1 << "%; фасовка: " << data_.param2 << " ед./короб";
    return out.str();
}

} // namespace warehouse::core

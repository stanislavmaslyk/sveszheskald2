#include "warehouse/core/ProductFactory.hpp"
#include "warehouse/core/ChilledProduct.hpp"
#include "warehouse/core/DryShelfProduct.hpp"
#include "warehouse/core/ExciseAlcoholProduct.hpp"
#include "warehouse/core/FrozenProduct.hpp"
#include "warehouse/exceptions/InputException.hpp"

namespace warehouse::core
{
std::unique_ptr<GroceryProduct> make_product(const core::ProductRecord& record)
{
    switch (record.storage_type)
    {
    case StorageTypeTag::Chilled:
        return std::make_unique<ChilledProduct>(record);
    case StorageTypeTag::Frozen:
        return std::make_unique<FrozenProduct>(record);
    case StorageTypeTag::DryShelf:
        return std::make_unique<DryShelfProduct>(record);
    case StorageTypeTag::ExciseAlcohol:
        return std::make_unique<ExciseAlcoholProduct>(record);
    }
    throw exceptions::InputException(exceptions::UnknownType, "Неизвестный тип хранения");
}
} // namespace warehouse::core

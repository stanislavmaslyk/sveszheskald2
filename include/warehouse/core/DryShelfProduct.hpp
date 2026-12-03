#pragma once
#include "warehouse/core/GroceryProduct.hpp"

namespace warehouse::core
{
class DryShelfProduct final : public GroceryProduct
{
public:
    explicit DryShelfProduct(core::ProductRecord data);
    StorageZone get_storage_zone() const noexcept override;
    std::string get_storage_conditions() const override;
};
} // namespace warehouse::core

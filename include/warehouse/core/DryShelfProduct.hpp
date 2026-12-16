#pragma once
#include "warehouse/core/GroceryProduct.hpp"

namespace warehouse::core
{
class DryShelfProduct final : public GroceryProduct
{
private:
    double max_humidity_percent_;
    double units_per_box_;

public:
    explicit DryShelfProduct(const ProductRecord& record);
    StorageZone get_storage_zone() const noexcept override;
    std::string get_storage_conditions() const override;
};
} // namespace warehouse::core

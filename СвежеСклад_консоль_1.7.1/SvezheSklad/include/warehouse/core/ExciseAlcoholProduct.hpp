#pragma once
#include "warehouse/core/GroceryProduct.hpp"

namespace warehouse::core
{
class ExciseAlcoholProduct final : public GroceryProduct
{
private:
    double strength_percent_;
    double container_volume_l_;
    std::string excise_stamp_;

    bool has_excise_stamp() const noexcept;

public:
    explicit ExciseAlcoholProduct(const ProductRecord& record);
    StorageZone get_storage_zone() const noexcept override;
    std::string get_storage_conditions() const override;
    void dispatch(double amount) override;
    bool can_sell() const noexcept override;
    double calculate_conditioned_value() const override;
    double calculate_daily_storage_cost() const override;
};
} // namespace warehouse::core

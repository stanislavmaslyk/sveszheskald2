#pragma once
#include "warehouse/core/TemperatureControlledProduct.hpp"

namespace warehouse::core
{
class FrozenProduct final : public TemperatureControlledProduct
{
private:
    int defrost_minutes_;

    double get_energy_tariff() const override;

public:
    explicit FrozenProduct(const ProductRecord& record);
    StorageZone get_storage_zone() const noexcept override;
    std::string get_storage_conditions() const override;
};
} // namespace warehouse::core

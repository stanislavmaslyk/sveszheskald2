#pragma once
#include "warehouse/core/TemperatureControlledProduct.hpp"

namespace warehouse::core
{
class ChilledProduct final : public TemperatureControlledProduct
{
private:
    double min_temperature_c_;
    double shrinkage_percent_;

    double get_energy_tariff() const override;

public:
    explicit ChilledProduct(const ProductRecord& record);
    StorageZone get_storage_zone() const noexcept override;
    std::string get_storage_conditions() const override;
    double calculate_conditioned_value() const override;
};
} // namespace warehouse::core

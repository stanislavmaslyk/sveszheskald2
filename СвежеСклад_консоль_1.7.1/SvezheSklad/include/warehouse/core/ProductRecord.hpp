#pragma once

#include "warehouse/core/GroceryTypes.hpp"

#include <string>

namespace warehouse::core
{

// Запись для каталога, ввода и файлов, не внутреннее состояние Product.
// Выбранный storage_type определяет используемые свойства; остальные в каталоге нулевые/пустые.
// quantity/days_until_expiry в каталоге равны нулю; make_stock_record задаёт их из партии.
struct ProductRecord
{
    core::StorageTypeTag storage_type{};

    std::string sku;
    std::string name;
    core::GroceryCategory category{};
    core::UnitOfMeasure unit{};

    double price_byn{0.0};
    double quantity{0.0};
    double min_threshold{0.0};
    int days_until_expiry{0};

    double min_temperature_c{};
    double max_temperature_c{};
    double shrinkage_percent{};
    int defrost_minutes{};
    double max_humidity_percent{};
    double units_per_box{};
    double strength_percent{};
    double container_volume_l{};
    std::string excise_stamp;

    bool operator==(const ProductRecord&) const = default;
};

} // namespace warehouse::core

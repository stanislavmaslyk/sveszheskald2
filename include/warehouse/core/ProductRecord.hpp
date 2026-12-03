#pragma once

#include "warehouse/core/GroceryTypes.hpp"

#include <string>

namespace warehouse::core
{

// Плоская запись общей карточки. Остаток и продажи принадлежат Stock, не каталогу.
// param1/2/3: охлаждение — min/max °C и усушка; заморозка — °C и минуты;
// сухой склад — влажность и упаковка; алкоголь — крепость и объём, text_param — марка.
// quantity и days_until_expiry в каталоге равны нулю; make_stock_record заполняет их из партии.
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

    double param1{0.0};
    double param2{0.0};
    double param3{0.0};
    std::string text_param;

    bool operator==(const ProductRecord&) const = default;
};

} // namespace warehouse::core

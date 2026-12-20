#pragma once
#include "warehouse/core/Date.hpp"

namespace warehouse
{
// Одна партия артикула на складе; sold — накопленное количество продаж, а не журнал операций.
struct Stock
{
    double quantity{}, sold{};
    core::Date expiry;
    bool operator==(const Stock&) const = default;
};
} // namespace warehouse

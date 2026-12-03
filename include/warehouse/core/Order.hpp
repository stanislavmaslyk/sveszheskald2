#pragma once
#include <string>

namespace warehouse
{
enum class OrderStatus
{
    Open = 0,
    Received = 1,
    Cancelled = 2
};

struct Order
{
    std::string id, warehouse, sku, supplier;
    double quantity{};
    OrderStatus status{OrderStatus::Open};
    bool operator==(const Order&) const = default;
};
} // namespace warehouse

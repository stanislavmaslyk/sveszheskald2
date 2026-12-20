#pragma once
#include "warehouse/core/Order.hpp"
#include "warehouse/core/ProductRecord.hpp"
#include "warehouse/core/Warehouse.hpp"
#include <vector>

namespace warehouse
{
// Один согласованный снимок базы: каталог общий, складские остатки и заявки ссылаются на него.
struct State
{
    std::map<std::string, core::ProductRecord> catalog;
    std::map<std::string, Warehouse> warehouses;
    std::vector<Order> orders;
    // Общий счётчик складов и заявок, поэтому ID в отдельной таблице могут идти с пропусками.
    unsigned long long next_id{1};
    bool operator==(const State&) const = default;
};
} // namespace warehouse

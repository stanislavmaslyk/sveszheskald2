#pragma once
#include "warehouse/core/Stock.hpp"
#include <map>
#include <string>

namespace warehouse
{
struct Warehouse
{
    std::string id, name, responsible;
    std::map<std::string, Stock> stock;
    double loss{};
    bool operator==(const Warehouse&) const = default;
};
} // namespace warehouse

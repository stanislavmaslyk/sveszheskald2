#pragma once
#include "warehouse/core/Date.hpp"
#include <string>
#include <vector>

namespace warehouse
{
struct DistributionLine
{
    std::string warehouse;
    double before{}, after{};
};

struct DistributionPlan
{
    std::string sku;
    core::Date expiry;
    std::vector<DistributionLine> lines;
};
} // namespace warehouse

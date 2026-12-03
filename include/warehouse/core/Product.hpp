#pragma once
#include <string_view>

namespace warehouse::core
{
class Product
{
public:
    virtual ~Product() = default;
    virtual std::string_view get_sku() const noexcept = 0;
    virtual std::string_view get_name() const noexcept = 0;
    virtual double calculate_conditioned_value() const = 0;
};
} // namespace warehouse::core

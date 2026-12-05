#include "warehouse/core/Product.hpp"
#include "warehouse/exceptions/InputException.hpp"
#include "warehouse/validation/Text.hpp"
#include <cmath>
#include <utility>

namespace warehouse::core
{
Product::Product(std::string sku, std::string name, double price_byn)
    : sku_(std::move(sku)), name_(std::move(name)), price_byn_(price_byn)
{
    validation::validate_identifier(sku_);
    validation::validate_text(name_, 200);
    exceptions::require(std::isfinite(price_byn_) && price_byn_ >= 0.01 && price_byn_ <= 1e7 &&
                            price_byn_ == std::round(price_byn_ * 100) / 100,
                        "Цена: от 0,01 до 10 млн BYN, два знака после запятой");
}

std::string_view Product::get_sku() const noexcept
{
    return sku_;
}

std::string_view Product::get_name() const noexcept
{
    return name_;
}

double Product::get_price_byn() const noexcept
{
    return price_byn_;
}
} // namespace warehouse::core

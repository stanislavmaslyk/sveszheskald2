#include "warehouse/core/Product.hpp"
#include "warehouse/exceptions/InputException.hpp"
#include "warehouse/validation/TextValidator.hpp"
#include <cmath>
#include <utility>

namespace warehouse::core
{
Product::Product(std::string sku, std::string name, double price_byn)
    : sku_(std::move(sku)), name_(std::move(name)), price_byn_(price_byn)
{
    validation::TextValidator::checkArticle(sku_);
    validation::TextValidator::checkText(name_, 200);
    validate_price(price_byn_);
}

void Product::validate_price(double price_byn)
{
    if (!std::isfinite(price_byn) || price_byn < 0.01 || price_byn > 1e7 ||
        price_byn != std::round(price_byn * 100) / 100)
    {
        throw exceptions::InputException(exceptions::BusinessRule,
                                         "Цена: от 0,01 до 10 млн BYN, два знака после запятой");
    }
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

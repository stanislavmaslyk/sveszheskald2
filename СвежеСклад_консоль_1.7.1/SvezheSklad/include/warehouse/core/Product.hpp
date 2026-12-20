#pragma once
#include <string>
#include <string_view>

namespace warehouse::core
{
// Любой товар имеет артикул, название и цену; способ оценки задаёт наследник.
class Product
{
private:
    std::string sku_;
    std::string name_;
    double price_byn_;

protected:
    Product(std::string sku, std::string name, double price_byn);

public:
    virtual ~Product() = default;
    static void validate_price(double price_byn);
    std::string_view get_sku() const noexcept;
    std::string_view get_name() const noexcept;
    double get_price_byn() const noexcept;
    virtual double calculate_conditioned_value() const = 0;
};
} // namespace warehouse::core

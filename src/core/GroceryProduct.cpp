#include "warehouse/core/GroceryProduct.hpp"
#include "warehouse/core/Inventory.hpp"
#include "warehouse/core/Money.hpp"
#include "warehouse/validation/Text.hpp"
#include <cmath>
#include <utility>

namespace warehouse::core
{
GroceryProduct::GroceryProduct(core::ProductRecord data) : data_(std::move(data))
{
    const auto& record = data_;
    require(int(record.storage_type) >= 1 && int(record.storage_type) <= 4, "Неизвестный тип хранения");
    validation::validate_identifier(record.sku);
    validation::validate_text(record.name, 200);
    require(category_from_id(int(record.category)).has_value() && unit_from_id(int(record.unit)).has_value(),
            "Неизвестная категория или единица");
    require(std::isfinite(record.price_byn) && record.price_byn >= 0.01 && record.price_byn <= 1e7 &&
                record.price_byn == std::round(record.price_byn * 100) / 100,
            "Цена: от 0,01 до 10 млн BYN, два знака после запятой");
    validate_amount(record.quantity, record.unit, true);
    validate_amount(record.min_threshold, record.unit, true);
    require(std::isfinite(record.param1) && std::isfinite(record.param2) && std::isfinite(record.param3),
            "Параметры хранения должны быть конечными");
    validation::validate_text(record.text_param, 200, true);
}

std::string_view GroceryProduct::get_sku() const noexcept
{
    return data_.sku;
}

std::string_view GroceryProduct::get_name() const noexcept
{
    return data_.name;
}

double GroceryProduct::get_quantity() const noexcept
{
    return data_.quantity;
}

bool GroceryProduct::is_expired() const noexcept
{
    return data_.days_until_expiry <= 0;
}

bool GroceryProduct::is_deficit() const noexcept
{
    return data_.quantity <= data_.min_threshold;
}

ShelfLifeStatus GroceryProduct::get_shelf_life_status() const noexcept
{
    return is_expired()                   ? ShelfLifeStatus::Expired
           : data_.days_until_expiry <= 3 ? ShelfLifeStatus::CriticalFEFO
                                          : ShelfLifeStatus::Fresh;
}

double GroceryProduct::calculate_write_off_loss() const
{
    return is_expired()
               ? Money::from_byn(static_cast<long double>(data_.quantity) * data_.price_byn).get_byn()
               : 0;
}

void GroceryProduct::receive(double amount)
{
    validate_amount(amount, data_.unit);
    // Проверяем округлённую сумму: вычитание остатка из лимита могло бы дать двоичную погрешность.
    const auto quantity = round_quantity(data_.quantity + amount);
    require(quantity <= 1e9, "Превышен максимальный остаток (1 млрд)");
    data_.quantity = quantity;
}

void GroceryProduct::dispatch(double amount)
{
    validate_amount(amount, data_.unit);
    require(!is_expired(), "Отгрузка просроченного товара запрещена: сначала выполните списание");
    require(amount <= data_.quantity, "Недостаточно товара на складе");
    data_.quantity = round_quantity(data_.quantity - amount);
}

bool GroceryProduct::can_sell() const noexcept
{
    return data_.quantity > 0 && !is_expired();
}

double GroceryProduct::calculate_conditioned_value() const
{
    return is_expired()
               ? 0
               : Money::from_byn(static_cast<long double>(data_.quantity) * data_.price_byn).get_byn();
}

double GroceryProduct::calculate_daily_storage_cost() const
{
    return data_.quantity * 0.02;
}

} // namespace warehouse::core

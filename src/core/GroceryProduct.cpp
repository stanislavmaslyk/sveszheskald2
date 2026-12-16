#include "warehouse/core/GroceryProduct.hpp"
#include "warehouse/core/Inventory.hpp"
#include "warehouse/core/Money.hpp"

namespace warehouse::core
{
GroceryProduct::GroceryProduct(const ProductRecord& record)
    : Product(record.sku, record.name, record.price_byn), category_(record.category), unit_(record.unit),
      quantity_(record.quantity), min_threshold_(record.min_threshold),
      days_until_expiry_(record.days_until_expiry)
{
    require(category_from_id(int(category_)).has_value() && unit_from_id(int(unit_)).has_value(),
            "Неизвестная категория или единица");
    validate_amount(quantity_, unit_, true);
    validate_amount(min_threshold_, unit_, true);
}

GroceryCategory GroceryProduct::get_category() const noexcept
{
    return category_;
}

UnitOfMeasure GroceryProduct::get_unit() const noexcept
{
    return unit_;
}

double GroceryProduct::get_quantity() const noexcept
{
    return quantity_;
}

int GroceryProduct::get_days_until_expiry() const noexcept
{
    return days_until_expiry_;
}

bool GroceryProduct::is_expired() const noexcept
{
    return days_until_expiry_ <= 0;
}

bool GroceryProduct::is_deficit() const noexcept
{
    return quantity_ <= min_threshold_;
}

ShelfLifeStatus GroceryProduct::get_shelf_life_status() const noexcept
{
    if (is_expired())
    {
        return ShelfLifeStatus::Expired;
    }
    return days_until_expiry_ <= 3 ? ShelfLifeStatus::CriticalFEFO : ShelfLifeStatus::Fresh;
}

double GroceryProduct::calculate_write_off_loss() const
{
    return is_expired() ? Money::from_byn(static_cast<long double>(quantity_) * get_price_byn()).get_byn()
                        : 0;
}

void GroceryProduct::receive(double amount)
{
    validate_amount(amount, unit_);
    // Проверяем округлённую сумму: вычитание остатка из лимита могло бы дать двоичную погрешность.
    const auto quantity = round_quantity(quantity_ + amount);
    require(quantity <= 1e9, "Превышен максимальный остаток (1 млрд)");
    quantity_ = quantity;
}

void GroceryProduct::dispatch(double amount)
{
    validate_amount(amount, unit_);
    require(!is_expired(), "Отгрузка просроченного товара запрещена: сначала выполните списание");
    require(amount <= quantity_, "Недостаточно товара на складе");
    quantity_ = round_quantity(quantity_ - amount);
}

bool GroceryProduct::can_sell() const noexcept
{
    return quantity_ > 0 && !is_expired();
}

double GroceryProduct::calculate_conditioned_value() const
{
    return is_expired() ? 0
                        : Money::from_byn(static_cast<long double>(quantity_) * get_price_byn()).get_byn();
}

double GroceryProduct::calculate_daily_storage_cost() const
{
    return quantity_ * 0.02;
}

} // namespace warehouse::core

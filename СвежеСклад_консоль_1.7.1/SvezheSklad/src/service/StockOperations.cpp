#include "warehouse/core/Money.hpp"
#include "warehouse/core/ProductFactory.hpp"
#include "warehouse/service/InventoryService.hpp"
#include <algorithm>

namespace warehouse::service
{
namespace
{
Stock& stock_in(State& state, const std::string& id, const std::string& sku)
{
    require(state.warehouses.contains(id), "Склад не найден");
    auto& stocks = state.warehouses.at(id).stock;
    require(stocks.contains(sku), "На этом складе нет позиции. Выполните приёмку");
    return stocks.at(sku);
}
} // namespace

void InventoryService::receive_into(State& state, const std::string& warehouse, const std::string& sku,
                                    double amount, core::Date expiry) const
{
    require(state.warehouses.contains(warehouse) && state.catalog.contains(sku), "Склад или товар не найден");
    const auto& record = state.catalog.at(sku);
    validate_amount(amount, record.unit);
    require(expiry.is_valid() && expiry >= today_, "Принимать просроченное нельзя", exceptions::InvalidDate);
    // Приёмка может создать позицию. Существующая ненулевая партия должна иметь ту же дату годности.
    auto& stock = state.warehouses.at(warehouse).stock[sku];
    require(stock.quantity == 0 || stock.expiry == expiry, "Нельзя смешивать партии с разными датами");
    auto product =
        core::make_product(make_stock_record(record, Stock{stock.quantity, stock.sold, expiry}, today_));
    product->receive(amount);
    stock.quantity = product->get_quantity();
    stock.expiry = expiry;
}

void InventoryService::receive(const std::string& warehouse, const std::string& sku, double amount,
                               core::Date expiry)
{
    State next = state_;
    receive_into(next, warehouse, sku, amount, expiry);
    commit(std::move(next), "Приёмка");
}

bool InventoryService::correct_stock(const std::string& warehouse, const std::string& sku, double amount,
                                     core::Date expiry)
{
    require(state_.catalog.contains(sku), "Товар не найден");
    validate_amount(amount, state_.catalog.at(sku).unit, true);
    require(expiry.is_valid(), "Неверная дата", exceptions::InvalidDate);
    State next = state_;
    auto& stock = stock_in(next, warehouse, sku);
    require(amount == 0 || expiry >= today_ || (expiry == stock.expiry && amount <= stock.quantity),
            "Корректировка не должна создавать или увеличивать просроченный остаток");
    stock.quantity = amount;
    stock.expiry = expiry;
    return commit(std::move(next), "Корректировка остатка");
}

void InventoryService::sell(const std::string& warehouse, const std::string& sku, double amount)
{
    State next = state_;
    auto& stock = stock_in(next, warehouse, sku);
    auto product = core::make_product(make_stock_record(next.catalog.at(sku), stock, today_));
    product->dispatch(amount);
    stock.quantity = product->get_quantity();
    stock.sold = round_quantity(stock.sold + amount);
    commit(std::move(next), "Продажа");
}

void InventoryService::transfer(const std::string& from, const std::string& to, const std::string& sku,
                                double amount)
{
    require(from != to, "Нужны разные склады");
    State next = state_;
    auto& stock = stock_in(next, from, sku);
    auto product = core::make_product(make_stock_record(next.catalog.at(sku), stock, today_));
    product->dispatch(amount);
    const auto expiry = stock.expiry;
    stock.quantity = product->get_quantity();
    // Отгрузка и приёмка меняют только next; при ошибке получателя рабочая база останется прежней.
    receive_into(next, to, sku, amount, expiry);
    commit(std::move(next), "Перемещение");
}

void InventoryService::write_off(const std::string& warehouse, const std::string& sku)
{
    State next = state_;
    auto& stock = stock_in(next, warehouse, sku);
    require(stock.quantity > 0 && stock.expiry < today_, "Списывается только просроченный ненулевой остаток");
    auto loss = core::Money::from_byn(next.warehouses.at(warehouse).loss);
    loss += core::Money::from_byn(static_cast<long double>(stock.quantity) * next.catalog.at(sku).price_byn);
    next.warehouses.at(warehouse).loss = loss.get_byn();
    stock.quantity = 0;
    commit(std::move(next), "Списание просрочки");
}

std::string InventoryService::create_order(const std::string& warehouse, const std::string& sku,
                                           double amount, std::string supplier)
{
    State next = state_;
    const auto id = generate_id(next);
    next.orders.push_back({id, warehouse, sku, std::move(supplier), amount, OrderStatus::Open});
    commit(std::move(next), "Заявка поставщику");
    return id;
}

void InventoryService::process_order(const std::string& id, bool receiving, core::Date expiry)
{
    State next = state_;
    auto it = std::ranges::find(next.orders, id, &Order::id);
    require(it != next.orders.end() && it->status == OrderStatus::Open, "Выберите открытую заявку");
    if (receiving)
    {
        receive_into(next, it->warehouse, it->sku, it->quantity, expiry);
    }
    // При приёмке статус закрывается в той же транзакции, что и остаток: повторно принять заявку нельзя.
    it->status = receiving ? OrderStatus::Received : OrderStatus::Cancelled;
    commit(std::move(next), receiving ? "Приёмка заявки" : "Отмена заявки");
}
} // namespace warehouse::service

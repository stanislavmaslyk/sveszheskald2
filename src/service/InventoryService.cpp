#include "warehouse/service/InventoryService.hpp"
#include "warehouse/core/Money.hpp"
#include "warehouse/core/ProductFactory.hpp"
#include "warehouse/validation/InputValidator.hpp"
#include <algorithm>
#include <utility>

namespace warehouse::service
{
InventoryService::InventoryService(std::shared_ptr<storage::StateStore> store, core::Date today)
    : store_(std::move(store)), today_(today)
{
    require(store_ && today_.is_valid(), "Неверные параметры сервиса", exceptions::InvalidArgument);
    state_ = store_->load();
    validate_state(state_);
}

const State& InventoryService::get_state() const noexcept
{
    return state_;
}

core::Date InventoryService::get_today() const noexcept
{
    return today_;
}

void InventoryService::set_today(core::Date date)
{
    require(date.is_valid(), "Неверная дата", exceptions::InvalidDate);
    today_ = date;
}

bool InventoryService::commit(State next, const std::string& label)
{
    validate_state(next);
    // Пустая операция не пишет файлы, не занимает шаг undo и не уничтожает возможность redo.
    if (next == state_)
    {
        return false;
    }
    // Память для undo выделяется до записи. После публикации только noexcept-перемещение.
    undo_.push_back(Revision{state_, label});
    try
    {
        store_->save(next);
    }
    catch (...)
    {
        undo_.pop_back();
        throw;
    }
    static_assert(std::is_nothrow_move_assignable_v<State>);
    state_ = std::move(next);
    // Новое изменение создаёт другую ветку истории: прежний путь повтора больше не подходит.
    redo_.clear();
    if (undo_.size() > 50)
    {
        undo_.pop_front();
    }
    return true;
}

void InventoryService::restore_revision(containers::Deque<Revision>& from, containers::Deque<Revision>& to)
{
    require(!from.empty(), "Нет доступного действия");
    // Undo и redo симметричны: сначала сохраняем состояние на диске, затем переносим шаг между очередями.
    State next = from.back().state;
    to.push_back(Revision{state_, from.back().label});
    try
    {
        store_->save(next);
    }
    catch (...)
    {
        to.pop_back();
        throw;
    }
    state_ = std::move(next);
    from.pop_back();
}

std::string_view InventoryService::get_undo_label() const noexcept
{
    return can_undo() ? std::string_view(undo_.back().label) : std::string_view{};
}

std::string_view InventoryService::get_redo_label() const noexcept
{
    return can_redo() ? std::string_view(redo_.back().label) : std::string_view{};
}

bool InventoryService::can_undo() const noexcept
{
    return !undo_.empty();
}

bool InventoryService::can_redo() const noexcept
{
    return !redo_.empty();
}

void InventoryService::undo()
{
    restore_revision(undo_, redo_);
}

void InventoryService::redo()
{
    restore_revision(redo_, undo_);
}

std::string InventoryService::add_warehouse(std::string name, std::string surname)
{
    State next = state_;
    const auto id = generate_id(next);
    next.warehouses.emplace(id, Warehouse{id, std::move(name), std::move(surname), {}, 0});
    commit(std::move(next), "Создание склада");
    return id;
}

bool InventoryService::edit_warehouse(const std::string& id, std::string name, std::string surname)
{
    require(state_.warehouses.contains(id), "Склад не найден");
    State next = state_;
    auto& warehouse = next.warehouses.at(id);
    warehouse.name = std::move(name);
    warehouse.responsible = std::move(surname);
    return commit(std::move(next), "Редактирование склада");
}

void InventoryService::remove_warehouse(const std::string& id, bool with_history)
{
    require(state_.warehouses.contains(id), "Склад не найден");
    const auto& warehouse = state_.warehouses.at(id);
    bool history = warehouse.loss > 0;
    for (const auto& [sku, stock] : warehouse.stock)
    {
        require(stock.quantity == 0, "Сначала освободите склад от остатков");
        history = history || stock.sold > 0;
    }
    for (const auto& order : state_.orders)
    {
        if (order.warehouse == id)
        {
            require(order.status != OrderStatus::Open, "Сначала примите или отмените открытые заявки");
            history = true;
        }
    }
    require(!history || with_history, "Удаление истории требует явного подтверждения");
    State next = state_;
    next.warehouses.erase(id);
    std::erase_if(next.orders,
                  [&](const Order& order)
                  {
                      return order.warehouse == id;
                  });
    commit(std::move(next), "Удаление склада");
}

void InventoryService::add_product(core::ProductRecord record, const std::string& warehouse, double quantity,
                                   core::Date expiry)
{
    require(state_.warehouses.contains(warehouse), "Склад не найден");
    require(!state_.catalog.contains(record.sku), "Артикул уже есть. Для другого склада используйте приёмку");
    record.quantity = 0;
    record.days_until_expiry = 0;
    (void)core::make_product(record);
    validate_amount(quantity, record.unit, true);
    require(expiry.is_valid(), "Неверная дата", exceptions::InvalidDate);
    require(quantity == 0 || expiry >= today_, "Новый остаток не может быть просрочен");
    State next = state_;
    next.catalog.emplace(record.sku, record);
    next.warehouses.at(warehouse).stock.emplace(record.sku, Stock{quantity, 0, expiry});
    commit(std::move(next), "Добавление товара");
}

bool InventoryService::edit_product(const std::string& sku, core::ProductRecord record)
{
    require(state_.catalog.contains(sku) && sku == record.sku, "Существующий артикул менять нельзя");
    require(record.unit == state_.catalog.at(sku).unit || !is_product_in_use(state_, sku),
            "Единица связана с остатками, продажами или заявками");
    record.quantity = 0;
    record.days_until_expiry = 0;
    State next = state_;
    next.catalog.at(sku) = std::move(record);
    return commit(std::move(next), "Редактирование карточки");
}

void InventoryService::remove_product(const std::string& sku)
{
    require(state_.catalog.contains(sku), "Товар не найден");
    require(!is_product_in_use(state_, sku), "Карточка связана с остатками, продажами или заявками");
    State next = state_;
    next.catalog.erase(sku);
    for (auto& [id, warehouse] : next.warehouses)
    {
        warehouse.stock.erase(sku);
    }
    commit(std::move(next), "Удаление товара");
}
} // namespace warehouse::service

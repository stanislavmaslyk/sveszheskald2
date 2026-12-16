#include "warehouse/core/Inventory.hpp"
#include "warehouse/core/Money.hpp"
#include "warehouse/core/ProductFactory.hpp"
#include "warehouse/validation/InputValidator.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>

namespace warehouse
{
double round_quantity(double value)
{
    return std::round(value * 1000) / 1000;
}

void validate_amount(double value, core::UnitOfMeasure unit, bool allow_zero)
{
    require(core::unit_from_id(int(unit)).has_value(), "Неизвестная единица количества",
            exceptions::InvalidArgument);
    require(std::isfinite(value) && value >= 0 && value <= 1e9 && (allow_zero || value > 0),
            "Количество: больше нуля, не более 1 млрд");
    // Ввод не округляем: сверхточное значение нельзя незаметно превратить в допустимое количество.
    const double scale = unit == core::UnitOfMeasure::Pieces ? 1 : 1000;
    require(value == std::round(value * scale) / scale, "Штуки — целые; кг/л — до 3 дробных знаков");
}

std::string generate_id(State& state)
{
    require(state.next_id < static_cast<unsigned long long>(std::numeric_limits<long long>::max()),
            "Исчерпаны идентификаторы");
    return std::to_string(state.next_id++);
}

core::ProductRecord make_stock_record(const core::ProductRecord& record, const Stock& stock, core::Date today)
{
    auto result = record;
    result.quantity = stock.quantity;
    // Дата годности включительна: в последний допустимый день остаётся один день, а не ноль.
    result.days_until_expiry = today.days_to(stock.expiry) + 1;
    return result;
}

bool is_product_in_use(const State& state, const std::string& sku)
{
    for (const auto& [id, warehouse] : state.warehouses)
    {
        const auto it = warehouse.stock.find(sku);
        if (it != warehouse.stock.end() && (it->second.quantity != 0 || it->second.sold != 0))
        {
            return true;
        }
    }
    return std::ranges::any_of(state.orders,
                               [&](const Order& order)
                               {
                                   return order.sku == sku;
                               });
}

void validate_state(const State& state)
{
    require(state.catalog.size() <= 10000 && state.warehouses.size() <= 1000 && state.orders.size() <= 100000,
            "Превышен лимит базы");
    for (const auto& [sku, record] : state.catalog)
    {
        require(sku == record.sku && record.quantity == 0 && record.days_until_expiry == 0,
                "Неверная карточка каталога");
        // В каталоге нет скрытых свойств другого типа: иначе они исчезли бы при сохранении.
        const auto type = record.storage_type;
        require((type == core::StorageTypeTag::Chilled ||
                 (record.min_temperature_c == 0 && record.shrinkage_percent == 0)) &&
                    (type == core::StorageTypeTag::Chilled || type == core::StorageTypeTag::Frozen ||
                     record.max_temperature_c == 0) &&
                    (type == core::StorageTypeTag::Frozen || record.defrost_minutes == 0) &&
                    (type == core::StorageTypeTag::DryShelf ||
                     (record.max_humidity_percent == 0 && record.units_per_box == 0)) &&
                    (type == core::StorageTypeTag::ExciseAlcohol ||
                     (record.strength_percent == 0 && record.container_volume_l == 0 &&
                      record.excise_stamp.empty())),
                "Карточка содержит свойства другого типа хранения");
        (void)core::make_product(record);
    }
    std::set<std::string> names, ids;
    const auto validate_id = [&](const std::string& id)
    {
        const auto number =
            validation::InputValidator::parse_integer(id, 1, std::numeric_limits<long long>::max());
        require(std::to_string(number) == id && static_cast<unsigned long long>(number) < state.next_id &&
                    ids.insert(id).second,
                "Неверный или повторный ID");
    };
    require(state.next_id > 0 &&
                state.next_id <= static_cast<unsigned long long>(std::numeric_limits<long long>::max()),
            "Неверный счётчик ID");
    for (const auto& [id, warehouse] : state.warehouses)
    {
        validate_id(id);
        require(id == warehouse.id, "Нарушен ключ склада");
        validation::InputValidator::validate_text(warehouse.name, 80);
        if (!warehouse.responsible.empty())
        {
            validation::InputValidator::validate_surname(warehouse.responsible);
        }
        require(names.insert(warehouse.name).second, "Название склада уже существует");
        require(core::Money::from_byn(warehouse.loss).get_byn() == warehouse.loss,
                "Убыток должен быть задан с точностью до копейки");
        require(warehouse.stock.size() <= 10000, "Слишком много позиций склада");
        for (const auto& [sku, stock] : warehouse.stock)
        {
            require(state.catalog.contains(sku) && stock.expiry.is_valid(),
                    "Неверная связь склада или дата партии");
            validate_amount(stock.quantity, state.catalog.at(sku).unit, true);
            validate_amount(stock.sold, state.catalog.at(sku).unit, true);
        }
    }
    std::set<std::pair<std::string, std::string>> opened;
    for (const auto& order : state.orders)
    {
        validate_id(order.id);
        require(state.warehouses.contains(order.warehouse) && state.catalog.contains(order.sku),
                "Неверная связь заявки");
        validation::InputValidator::validate_text(order.supplier, 200);
        validate_amount(order.quantity, state.catalog.at(order.sku).unit);
        require(order.status >= OrderStatus::Open && order.status <= OrderStatus::Cancelled,
                "Неверный статус заявки");
        if (order.status == OrderStatus::Open)
        {
            require(opened.emplace(order.warehouse, order.sku).second, "Открытая заявка уже есть");
        }
    }
}
} // namespace warehouse

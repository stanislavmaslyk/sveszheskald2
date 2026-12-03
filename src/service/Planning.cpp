#include "warehouse/algorithms/OrderedInsert.hpp"
#include "warehouse/core/ProductFactory.hpp"
#include "warehouse/service/InventoryService.hpp"
#include <algorithm>
#include <cmath>

namespace warehouse::service
{
containers::Deque<std::string> InventoryService::fefo(const std::string& warehouse) const
{
    require(state_.warehouses.contains(warehouse), "Склад не найден");
    const auto& stocks = state_.warehouses.at(warehouse).stock;
    containers::Deque<std::string> queue;
    for (const auto& [sku, stock] : stocks)
    {
        if (core::make_product(make_stock_record(state_.catalog.at(sku), stock, today_))->can_sell())
        {
            // Ближайший срок идёт первым; артикул делает порядок одинаковых дат воспроизводимым.
            algorithms::ordered_insert(queue, sku,
                                       [&](const auto& a, const auto& b)
                                       {
                                           return stocks.at(a).expiry == stocks.at(b).expiry
                                                      ? a < b
                                                      : stocks.at(a).expiry < stocks.at(b).expiry;
                                       });
        }
    }
    return queue;
}

DistributionPlan InventoryService::propose_distribution(const std::string& sku, core::Date expiry) const
{
    require(state_.catalog.contains(sku), "Товар не найден");
    require(expiry.is_valid() && expiry >= today_, "Выберите годную партию", exceptions::InvalidDate);
    const auto& record = state_.catalog.at(sku);
    const long long scale = record.unit == core::UnitOfMeasure::Pieces ? 1 : 1000;
    // В план входят склады с этой партией или без ненулевого остатка; другие партии не смешиваем.
    DistributionPlan plan{sku, expiry, {}};
    long long total = 0;
    for (const auto& [id, warehouse] : state_.warehouses)
    {
        const auto it = warehouse.stock.find(sku);
        const double quantity = it == warehouse.stock.end() ? 0 : it->second.quantity;
        if (quantity > 0 && it->second.expiry != expiry)
        {
            continue;
        }
        total += std::llround(quantity * scale);
        plan.lines.push_back({id, quantity, 0});
    }
    require(plan.lines.size() >= 2 && total > 0,
            "Нужны два склада без другой ненулевой партии и ненулевой общий остаток");
    // Свой алгоритм распределяет целые кванты; дробный остаток не теряется.
    // Остаток от деления раздаём первым складам по одному кванту, не теряя ни штуки/тысячной доли.
    const auto count = static_cast<long long>(plan.lines.size());
    for (std::size_t i = 0; i < plan.lines.size(); ++i)
    {
        plan.lines[i].after =
            double(total / count + (static_cast<long long>(i) < total % count ? 1 : 0)) / double(scale);
    }
    return plan;
}

void InventoryService::distribute(const DistributionPlan& plan)
{
    // Предпросмотр не блокирует учёт: перед применением заново проверяем состав складов и остатки.
    const auto fresh = propose_distribution(plan.sku, plan.expiry);
    require(fresh.lines.size() == plan.lines.size(), "Состав складов изменился. Получите новый план");
    const auto& record = state_.catalog.at(plan.sku);
    const long long scale = record.unit == core::UnitOfMeasure::Pieces ? 1 : 1000;
    long long before = 0, after = 0;
    bool changed = false;
    State next = state_;
    for (std::size_t i = 0; i < plan.lines.size(); ++i)
    {
        const auto& line = plan.lines[i];
        const auto& actual = fresh.lines[i];
        require(line.warehouse == actual.warehouse && line.before == actual.before,
                "Остатки изменились. Получите новый план");
        validate_amount(line.after, record.unit, true);
        before += std::llround(line.before * scale);
        after += std::llround(line.after * scale);
        changed = changed || line.before != line.after;
        auto& stocks = next.warehouses.at(line.warehouse).stock;
        if (line.after < line.before)
        {
            core::make_product(make_stock_record(record, stocks.at(plan.sku), today_))
                ->dispatch(round_quantity(line.before - line.after));
        }
        if (line.after > 0)
        {
            auto& stock = stocks[plan.sku];
            stock.quantity = line.after;
            stock.expiry = plan.expiry;
        }
        else if (stocks.contains(plan.sku))
        {
            stocks.at(plan.sku).quantity = 0;
        }
    }
    require(before == after && changed, "План должен сохранять количество и менять распределение");
    commit(std::move(next), "Распределение партии");
}
} // namespace warehouse::service

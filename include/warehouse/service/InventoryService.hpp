#pragma once
#include "warehouse/containers/Deque.hpp"
#include "warehouse/core/DistributionPlan.hpp"
#include "warehouse/core/GroceryProduct.hpp"
#include "warehouse/core/Inventory.hpp"
#include "warehouse/storage/StateStore.hpp"
#include <memory>
#include <stack>
#include <string_view>

namespace warehouse::service
{
// Один изменяемый сервис на хранилище. Сценарии готовят копию State и передают её commit.
class InventoryService
{
private:
    struct Revision
    {
        State state;
        std::string label;
    };

    State state_;
    std::shared_ptr<storage::StateStore> store_;
    core::Date today_;
    containers::Deque<Revision> undo_, redo_;
    bool commit(State next, const std::string& label);
    void restore_revision(containers::Deque<Revision>& from, containers::Deque<Revision>& to);
    void receive_into(State& state, const std::string& warehouse, const std::string& sku, double amount,
                      core::Date expiry) const;

public:
    explicit InventoryService(std::shared_ptr<storage::StateStore> store,
                              core::Date today = core::Date::current_date());
    InventoryService(const InventoryService&) = delete;
    InventoryService& operator=(const InventoryService&) = delete;
    const State& get_state() const noexcept;
    core::Date get_today() const noexcept;
    void set_today(core::Date date);
    std::string add_warehouse(std::string name, std::string surname);
    bool edit_warehouse(const std::string& id, std::string name, std::string surname);
    void remove_warehouse(const std::string& id, bool with_history = false);
    void add_product(core::ProductRecord record, const std::string& warehouse, double quantity,
                     core::Date expiry);
    bool edit_product(const std::string& sku, core::ProductRecord record);
    void remove_product(const std::string& sku);
    void receive(const std::string& warehouse, const std::string& sku, double amount, core::Date expiry);
    bool correct_stock(const std::string& warehouse, const std::string& sku, double amount,
                       core::Date expiry);
    void sell(const std::string& warehouse, const std::string& sku, double amount);
    void transfer(const std::string& from, const std::string& to, const std::string& sku, double amount);
    void write_off(const std::string& warehouse, const std::string& sku);
    std::string create_order(const std::string& warehouse, const std::string& sku, double amount,
                             std::string supplier);
    void process_order(const std::string& id, bool receiving, core::Date expiry = {});
    DistributionPlan propose_distribution(const std::string& sku, core::Date expiry) const;
    void distribute(const DistributionPlan& plan);
    containers::Deque<std::unique_ptr<core::GroceryProduct>> fefo(const std::string& warehouse) const;
    std::stack<std::unique_ptr<core::GroceryProduct>> get_stock_stack(const std::string& warehouse) const;
    std::string_view get_undo_label() const noexcept;
    std::string_view get_redo_label() const noexcept;
    bool can_undo() const noexcept;
    bool can_redo() const noexcept;
    void undo();
    void redo();
};
} // namespace warehouse::service

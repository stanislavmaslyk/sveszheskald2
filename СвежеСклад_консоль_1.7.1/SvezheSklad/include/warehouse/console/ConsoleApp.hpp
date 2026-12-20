#pragma once
#include "warehouse/console/Presentation.hpp"
#include "warehouse/service/InventoryService.hpp"
#include "warehouse/validation/InputValidator.hpp"

namespace warehouse::console
{
class ConsoleApp
{
private:
    service::InventoryService& service_;
    validation::InputValidator input_;
    std::ostream& out_;
    void report_saved(bool changed = true);
    std::string select_warehouse(const std::string& excluded = {});
    std::string select_product(const std::string& warehouse = {}, bool existing_only = false);
    void show_product_stock(const std::string& sku);
    void show_position(const std::string& warehouse, const std::string& sku);
    core::ProductRecord read_product(core::ProductRecord initial = {});
    void read_storage_properties(core::ProductRecord& record);
    void execute_command(int command);
    void handle_warehouse_command(int command);
    void handle_product_command(int command);
    void handle_stock_command(int command);
    void handle_order_command(int command);
    void show_catalog();
    void show_stock(const std::string& id, int filter);
    void handle_fefo();
    void handle_distribution();

public:
    ConsoleApp(service::InventoryService& service, std::istream& in, std::ostream& out);
    void run();
};
} // namespace warehouse::console

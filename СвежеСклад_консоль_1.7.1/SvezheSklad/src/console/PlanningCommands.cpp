#include "warehouse/console/ConsoleApp.hpp"
#include "warehouse/console/ProductInput.hpp"

namespace warehouse::console
{
void ConsoleApp::handle_fefo()
{
    const auto id = select_warehouse();
    const auto queue = service_.fefo(id);
    if (queue.empty())
    {
        out_ << "\nНет годных товаров, разрешённых к продаже.\n";
        return;
    }
    std::vector<Cells> rows;
    for (const auto& product : queue)
    {
        const std::string code(product->get_sku());
        const auto& stock = service_.get_state().warehouses.at(id).stock.at(code);
        rows.push_back(
            {std::to_string(rows.size() + 1), code + "\n" + std::string(product->get_name()),
             format_number(product->get_quantity()) + " " + std::string(core::to_string(product->get_unit())),
             stock.expiry.to_string()});
    }
    print_table(out_, {{"№", 4}, {"Артикул / наименование", 28}, {"Остаток", 14}, {"Годен по", 19}}, rows);
    const std::string first_sku(queue.front()->get_sku());
    if (input_.confirm("Продать первый товар очереди: " + first_sku + "?"))
    {
        const auto amount = readAmount(input_, "Количество", queue.front()->get_unit(), false, 1);
        service_.sell(id, first_sku, amount);
        report_saved();
    }
}

void ConsoleApp::handle_distribution()
{
    const auto code = select_product();
    show_product_stock(code);
    auto initial = service_.get_today();
    bool found = false;
    for (const auto& [id, selected_warehouse] : service_.get_state().warehouses)
    {
        const auto position = selected_warehouse.stock.find(code);
        if (position != selected_warehouse.stock.end() && position->second.quantity > 0 &&
            position->second.expiry >= service_.get_today() && (!found || position->second.expiry < initial))
        {
            initial = position->second.expiry;
            found = true;
        }
    }
    require(found, "Нет годных ненулевых партий. Выполните приёмку (10) или выберите другой товар");
    print_message(out_, Tone::Info,
                  "Введите дату годности партии из таблицы, не дату её поступления. "
                  "Нужны хотя бы два склада без другой ненулевой партии.");
    const auto date = input_.readDate("Годен по (выбор партии)", initial);
    const auto plan = service_.propose_distribution(code, date);
    print_message(out_, Tone::Info,
                  "Предпросмотр партии от " + date.to_string() + ". До подтверждения база не меняется.");
    out_ << "Склады с другой ненулевой партией исключены. Продажи сохранятся.\n";
    std::vector<Cells> rows;
    const auto unit = std::string(core::to_string(service_.get_state().catalog.at(code).unit));
    for (const auto& line : plan.lines)
    {
        rows.push_back({line.warehouse, service_.get_state().warehouses.at(line.warehouse).name,
                        format_number(line.before) + " " + unit, format_number(line.after) + " " + unit});
    }
    print_table(out_, {{"ID", 6}, {"Склад", 29}, {"Сейчас", 12}, {"После", 18}}, rows);
    if (input_.confirm("Применить показанный план одним действием?"))
    {
        service_.distribute(plan);
        report_saved();
    }
}
} // namespace warehouse::console

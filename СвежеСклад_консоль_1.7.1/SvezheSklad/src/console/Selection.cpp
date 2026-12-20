#include "warehouse/console/ConsoleApp.hpp"

namespace warehouse::console
{
std::string ConsoleApp::select_warehouse(const std::string& excluded)
{
    require(!service_.get_state().warehouses.empty(), "Нет складов. Сначала создайте склад (2)");
    require(excluded.empty() || service_.get_state().warehouses.size() > 1,
            "Для перемещения создайте второй склад (2)");
    handle_warehouse_command(1);
    print_message(out_, Tone::Info,
                  excluded.empty() ? "Введите ID из таблицы, а не номер строки. :q — отмена."
                                   : "Выберите другой склад; склад-источник " + excluded + " недоступен.");
    while (true)
    {
        const auto id = input_.readNonEmptyLine("ID склада", 20);
        if (!service_.get_state().warehouses.contains(id) || id == excluded)
        {
            print_message(out_, Tone::Error, "Выберите допустимый ID склада из таблицы или :q для отмены.");
            continue;
        }
        const auto& selected = service_.get_state().warehouses.at(id);
        print_message(out_, Tone::Info, "Выбран склад: " + id + " · " + selected.name);
        return id;
    }
}

std::string ConsoleApp::select_product(const std::string& warehouse_id, bool existing_only)
{
    require(!service_.get_state().catalog.empty(), "Каталог пуст. Добавьте товар (6)");
    if (!warehouse_id.empty())
    {
        print_message(out_, Tone::Info, "Текущие позиции выбранного склада:");
        show_stock(warehouse_id, 0);
    }
    if (existing_only)
    {
        require(!service_.get_state().warehouses.at(warehouse_id).stock.empty(),
                "На складе нет позиций. Сначала выполните приёмку (10)");
    }
    else
    {
        print_message(out_, Tone::Info, "Доступные карточки общего каталога:");
        show_catalog();
    }
    print_message(out_, Tone::Info,
                  existing_only
                      ? "Введите артикул позиции этого склада целиком. Статус и остаток показаны выше."
                      : "Введите артикул из каталога целиком. :q — отмена.");
    while (true)
    {
        const auto code = input_.readNonEmptyLine("Артикул", 80);
        if (!service_.get_state().catalog.contains(code) ||
            (existing_only && !service_.get_state().warehouses.at(warehouse_id).stock.contains(code)))
        {
            print_message(out_, Tone::Error,
                          "Такого артикула нет в показанном списке. Повторите выбор или :q.");
            continue;
        }
        const auto& record = service_.get_state().catalog.at(code);
        print_message(out_, Tone::Info,
                      "Выбран товар: " + code + " · " + record.name + " / " +
                          std::string(core::to_string(record.unit)));
        if (!warehouse_id.empty())
        {
            show_position(warehouse_id, code);
        }
        return code;
    }
}

void ConsoleApp::show_position(const std::string& id, const std::string& code)
{
    const auto& selected = service_.get_state().warehouses.at(id);
    const auto& record = service_.get_state().catalog.at(code);
    print_message(out_, Tone::Info,
                  "Склад " + id + " · " + selected.name + "; товар " + code + " · " + record.name);
    if (const auto found = selected.stock.find(code); found != selected.stock.end())
    {
        out_ << "Сейчас: " << format_number(found->second.quantity) << ' ' << core::to_string(record.unit)
             << " | Продано: " << format_number(found->second.sold)
             << " | Годен по: " << found->second.expiry.to_string() << '\n';
    }
    else
    {
        print_message(out_, Tone::Info, "На этом складе позиции пока нет. Её можно создать приёмкой.");
    }
}

void ConsoleApp::show_product_stock(const std::string& code)
{
    std::vector<Cells> rows;
    const auto unit = std::string(core::to_string(service_.get_state().catalog.at(code).unit));
    for (const auto& [id, selected_warehouse] : service_.get_state().warehouses)
    {
        const auto position = selected_warehouse.stock.find(code);
        if (position == selected_warehouse.stock.end())
        {
            continue;
        }
        const auto& stock = position->second;
        const auto status = stock.quantity == 0                   ? "Нулевой остаток"
                            : stock.expiry < service_.get_today() ? "ПРОСРОЧЕНА"
                                                                  : "Годная партия";
        rows.push_back(
            {id + " · " + selected_warehouse.name,
             format_number(stock.quantity) + " " + unit + " / " + format_number(stock.sold) + " " + unit,
             stock.expiry.to_string() + "\n" + status});
    }
    print_message(out_, Tone::Info, "Позиции товара " + code + " по складам:");
    print_table(out_, {{"ID / склад", 27}, {"Остаток / продано", 21}, {"Годен по / статус", 20}}, rows);
}
} // namespace warehouse::console

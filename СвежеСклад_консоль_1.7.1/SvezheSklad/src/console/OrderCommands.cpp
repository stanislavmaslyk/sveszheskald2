#include "warehouse/console/ConsoleApp.hpp"
#include "warehouse/console/ProductInput.hpp"
#include <algorithm>

namespace warehouse::console
{
void ConsoleApp::handle_order_command(int command)
{
    if (command == 15)
    {
        const auto id = select_warehouse();
        const auto code = select_product(id);
        print_message(out_, Tone::Info,
                      "Будет создана локальная заявка. Отправка поставщику — самостоятельно.");
        for (const auto& order : service_.get_state().orders)
        {
            if (order.warehouse == id && order.sku == code && order.status == OrderStatus::Open)
            {
                print_message(out_, Tone::Warning,
                              "Уже открыта заявка " + order.id + " · " + order.supplier +
                                  ". Просмотр — 16, приёмка — 17, отмена — 18.");
                return;
            }
        }
        const auto unit = service_.get_state().catalog.at(code).unit;
        const auto amount = readAmount(input_, "Заказать", unit, false, 1);
        const auto supplier = input_.readNonEmptyLine("Поставщик", 200);
        const auto created = service_.create_order(id, code, amount, supplier);
        print_message(out_, Tone::Success,
                      "Создана локальная заявка " + created + ". Отправьте её поставщику самостоятельно.");
        return;
    }
    std::vector<Cells> rows;
    for (const auto& order : service_.get_state().orders)
    {
        if (command != 16 && order.status != OrderStatus::Open)
        {
            continue;
        }
        const auto& state = service_.get_state();
        rows.push_back({order.id, order.warehouse + "\n" + state.warehouses.at(order.warehouse).name,
                        order.sku + "\n" + state.catalog.at(order.sku).name + "\n" +
                            format_number(order.quantity) + " " +
                            std::string(core::to_string(state.catalog.at(order.sku).unit)),
                        order.supplier + "\n" +
                            (order.status == OrderStatus::Open       ? "ОТКРЫТА"
                             : order.status == OrderStatus::Received ? "Принята"
                                                                     : "Отменена")});
    }
    print_message(out_, Tone::Info,
                  command == 16 ? "Все заявки; статус показан в последнем столбце."
                                : "Выберите открытую заявку из таблицы; закрытые недоступны.");
    print_table(out_, {{"ID", 6}, {"Склад", 12}, {"Товар / количество", 17}, {"Поставщик / статус", 30}},
                rows);
    if (rows.empty())
    {
        print_message(out_, Tone::Info, "Подходящих заявок нет. Создать заявку — команда 15.");
        return;
    }
    if (command == 16)
    {
        return;
    }
    const Order* selected = nullptr;
    while (!selected)
    {
        const auto id = input_.readNonEmptyLine("ID открытой заявки", 20);
        const auto found = std::ranges::find(service_.get_state().orders, id, &Order::id);
        if (found == service_.get_state().orders.end() || found->status != OrderStatus::Open)
        {
            print_message(out_, Tone::Error, "Выберите ID открытой заявки из таблицы или :q для отмены.");
            continue;
        }
        selected = &*found;
    }
    const auto id = selected->id;
    print_message(out_, Tone::Info,
                  "Заявка " + id + ": " + selected->supplier + ", " + format_number(selected->quantity) +
                      " " +
                      std::string(core::to_string(service_.get_state().catalog.at(selected->sku).unit)));
    show_position(selected->warehouse, selected->sku);
    if (command == 17)
    {
        print_message(out_, Tone::Info,
                      "Приёмка увеличит остаток. Дата должна совпадать с имеющейся ненулевой партией.");
        service_.process_order(id, true, input_.readDate("Годен по", service_.get_today()));
        report_saved();
    }
    else if (input_.confirm("Отменить заявку? Она останется в истории."))
    {
        service_.process_order(id, false);
        report_saved();
    }
}

} // namespace warehouse::console

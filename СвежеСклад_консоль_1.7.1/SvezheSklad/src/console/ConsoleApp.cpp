#include "warehouse/console/ConsoleApp.hpp"
#include "warehouse/console/Menu.hpp"

namespace warehouse::console
{
void ConsoleApp::report_saved(bool changed)
{
    print_message(out_, changed ? Tone::Success : Tone::Info,
                  changed ? "Операция выполнена. Данные сохранены." : "Данные не изменились.");
}

ConsoleApp::ConsoleApp(service::InventoryService& service, std::istream& in, std::ostream& out)
    : service_(service), input_(in, out), out_(out)
{
}

void ConsoleApp::run()
{
    print_heading(out_, "СвежеСклад");
    printMainMenu(out_);
    while (!input_.isEndOfInput())
    {
        out_ << "\nДата: " << service_.get_today().to_string()
             << " | Склады: " << service_.get_state().warehouses.size()
             << " | Товары: " << service_.get_state().catalog.size()
             << " | Заявки: " << service_.get_state().orders.size()
             << "\nОтмена: " << (service_.can_undo() ? service_.get_undo_label() : "нет")
             << " | Повтор: " << (service_.can_redo() ? service_.get_redo_label() : "нет") << '\n';
        try
        {
            const int command = int(input_.readInt("Команда (24 — меню)", 0, 24));
            if (command == 0)
            {
                break;
            }
            if (command == 24)
            {
                printMainMenu(out_);
                continue;
            }
            print_heading(out_, getCommandName(command));
            execute_command(command);
            // После основных команд показываем полное меню, после команд сеанса — короткую подсказку.
            if (command <= 20)
            {
                printMainMenu(out_);
            }
            else
            {
                printSessionMenu(out_);
            }
        }
        catch (const std::exception& error)
        {
            if (!input_.isEndOfInput())
            {
                input_.printError(error);
                printMainMenu(out_);
            }
        }
    }
    print_message(out_, Tone::Info, "Работа завершена. Успешные изменения сохранены.");
}

void ConsoleApp::execute_command(int command)
{
    switch (command)
    {
    case 1:
        handle_warehouse_command(1);
        break;
    case 2:
        handle_warehouse_command(2);
        break;
    case 3:
        handle_warehouse_command(3);
        break;
    case 4:
        handle_warehouse_command(4);
        break;
    case 5:
        handle_product_command(5);
        break;
    case 6:
        handle_product_command(6);
        break;
    case 7:
        handle_product_command(7);
        break;
    case 8:
        handle_product_command(8);
        break;
    case 9:
        handle_stock_command(9);
        break;
    case 10:
        handle_stock_command(10);
        break;
    case 11:
        handle_stock_command(11);
        break;
    case 12:
        handle_stock_command(12);
        break;
    case 13:
        handle_stock_command(13);
        break;
    case 14:
        handle_stock_command(14);
        break;
    case 15:
        handle_order_command(15);
        break;
    case 16:
        handle_order_command(16);
        break;
    case 17:
        handle_order_command(17);
        break;
    case 18:
        handle_order_command(18);
        break;
    case 19:
        handle_fefo();
        break;
    case 20:
        handle_distribution();
        break;
    case 21:
        service_.undo();
        report_saved();
        break;
    case 22:
        service_.redo();
        report_saved();
        break;
    case 23:
        print_message(out_, Tone::Info,
                      "Текущая дата учёта: " + service_.get_today().to_string() +
                          ". Изменение влияет на годность и FEFO только в этом сеансе.");
        service_.set_today(input_.readDate("Новая дата учёта", service_.get_today()));
        print_message(out_, Tone::Info, "Дата учёта изменена только для текущего сеанса.");
        break;
    default:
        throw exceptions::InputException(exceptions::InvalidArgument, "Неизвестная команда");
    }
}

void ConsoleApp::handle_warehouse_command(int command)
{
    if (command == 1)
    {
        std::vector<Cells> rows;
        for (const auto& [id, w] : service_.get_state().warehouses)
        {
            rows.push_back({id, w.name, w.responsible.empty() ? "—" : w.responsible,
                            format_number(w.loss, 2, false) + " BYN"});
        }
        print_table(out_, {{"ID", 4}, {"Склад", 26}, {"Ответственный", 18}, {"Убыток", 17}}, rows);
        print_message(out_, Tone::Info,
                      "ID — не номер строки. Счётчик общий для складов и заявок; пропуски нормальны.");
        return;
    }
    if (command == 2)
    {
        handle_warehouse_command(1);
        print_message(out_, Tone::Info, "Новый склад: ID будет назначен автоматически.");
    }
    const auto id = command == 2 ? std::string{} : select_warehouse();
    if (command == 4)
    {
        show_stock(id, 0);
        std::size_t open = 0, closed = 0;
        for (const auto& order : service_.get_state().orders)
        {
            if (order.warehouse == id)
            {
                if (order.status == OrderStatus::Open)
                {
                    ++open;
                }
                else
                {
                    ++closed;
                }
            }
        }
        print_message(out_, Tone::Info,
                      "Заявки склада: открытых " + std::to_string(open) + ", закрытых " +
                          std::to_string(closed) + ". Убыток показан в таблице складов.");
        if (input_.confirm("Удалить склад вместе с его продажами, списаниями и закрытыми заявками? Остатки и "
                           "открытые заявки запрещают удаление."))
        {
            service_.remove_warehouse(id, true);
            report_saved();
        }
        return;
    }
    const auto name = input_.readNonEmptyLine("Название склада", 80,
                                              id.empty() ? "" : service_.get_state().warehouses.at(id).name);
    const auto surname =
        input_.readSurname(id.empty() ? "" : service_.get_state().warehouses.at(id).responsible);
    if (command == 2)
    {
        const auto created = service_.add_warehouse(name, surname);
        print_message(out_, Tone::Success, "Создан склад ID " + created);
    }
    else
    {
        report_saved(service_.edit_warehouse(id, name, surname));
    }
}
} // namespace warehouse::console

#include "warehouse/console/ConsoleApp.hpp"
#include <array>

namespace warehouse::console
{
namespace
{
constexpr std::array<std::string_view, 25> commands{"Выход",
                                                    "Список складов",
                                                    "Создать склад",
                                                    "Изменить склад",
                                                    "Удалить склад",
                                                    "Каталог товаров",
                                                    "Добавить товар",
                                                    "Изменить карточку",
                                                    "Удалить карточку",
                                                    "Остатки и фильтры",
                                                    "Приёмка",
                                                    "Продажа",
                                                    "Перемещение",
                                                    "Корректировка",
                                                    "Списание просрочки",
                                                    "Создать заявку",
                                                    "Список заявок",
                                                    "Принять заявку",
                                                    "Отменить заявку",
                                                    "Очередь FEFO",
                                                    "Распределение партии",
                                                    "Отменить действие",
                                                    "Повторить действие",
                                                    "Дата учёта",
                                                    "Показать меню"};
}

void ConsoleApp::show_menu()
{
    print_table(
        out_, {{"Раздел", 13}, {"Команды", 58}},
        {{"Склады", "1 Список   · 2 Создать   · 3 Изменить   · 4 Удалить"},
         {"Товары", "5 Каталог  · 6 Добавить  · 7 Изменить   · 8 Удалить"},
         {"Остатки", "9 Просмотр · 10 Приёмка · 11 Продажа\n12 Переместить · 13 Корректировка · 14 Списать"},
         {"Заявки", "15 Создать · 16 Список  · 17 Принять   · 18 Отменить"},
         {"Алгоритмы", "19 Очередь FEFO        · 20 Распределение партии"},
         {"Сеанс", "21 Отменить действие   · 22 Повторить\n23 Дата учёта · 24 Показать меню · 0 Выход"}});
    print_message(out_, Tone::Info,
                  "Числа: точка или запятая. :q — отмена команды. EOF — выход.\n"
                  "Для буквального значения :q введите \\:q.");
}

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
    show_menu();
    while (!input_.has_ended())
    {
        out_ << "\nДата: " << service_.get_today().to_string()
             << " | Склады: " << service_.get_state().warehouses.size()
             << " | Товары: " << service_.get_state().catalog.size()
             << " | Заявки: " << service_.get_state().orders.size()
             << "\nОтмена: " << (service_.can_undo() ? service_.get_undo_label() : "нет")
             << " | Повтор: " << (service_.can_redo() ? service_.get_redo_label() : "нет") << '\n';
        try
        {
            const int command = int(input_.read_integer("Команда (24 — меню)", 0, 24));
            if (command == 0)
            {
                break;
            }
            if (command == 24)
            {
                show_menu();
                continue;
            }
            print_heading(out_, commands[static_cast<std::size_t>(command)]);
            execute_command(command);
            // После длинных списков возвращаем полную навигацию; коротким действиям сеанса достаточно
            // подсказки.
            if (command <= 20)
            {
                show_menu();
            }
            else
            {
                print_message(out_, Tone::Info, "Сеанс: 21 Отмена · 22 Повтор · 23 Дата · 24 Меню · 0 Выход");
            }
        }
        catch (const std::exception& error)
        {
            if (!input_.has_ended())
            {
                input_.report_error(error);
                show_menu();
            }
        }
    }
    print_message(out_, Tone::Info, "Работа завершена. Успешные изменения сохранены.");
}

void ConsoleApp::execute_command(int command)
{
    if (command <= 4)
    {
        handle_warehouse_command(command);
    }
    else if (command <= 8)
    {
        handle_product_command(command);
    }
    else if (command <= 14)
    {
        handle_stock_command(command);
    }
    else if (command <= 18)
    {
        handle_order_command(command);
    }
    else
    {
        switch (command)
        {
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
            service_.set_today(input_.read_date("Новая дата учёта", service_.get_today()));
            print_message(out_, Tone::Info, "Дата учёта изменена только для текущего сеанса.");
            break;
        default:
            throw exceptions::InputException(exceptions::InvalidArgument, "Неизвестная команда");
        }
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
    const auto name = input_.read_text("Название склада", 80,
                                       id.empty() ? "" : service_.get_state().warehouses.at(id).name);
    const auto surname =
        input_.read_surname(id.empty() ? "" : service_.get_state().warehouses.at(id).responsible);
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

#include "warehouse/console/Menu.hpp"
#include "warehouse/console/Presentation.hpp"
#include "warehouse/exceptions/InputException.hpp"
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

void printMainMenu(std::ostream& out)
{
    print_table(
        out, {{"Раздел", 13}, {"Команды", 58}},
        {{"Склады", "1 Список   · 2 Создать   · 3 Изменить   · 4 Удалить"},
         {"Товары", "5 Каталог  · 6 Добавить  · 7 Изменить   · 8 Удалить"},
         {"Остатки", "9 Просмотр · 10 Приёмка · 11 Продажа\n12 Переместить · 13 Корректировка · 14 Списать"},
         {"Заявки", "15 Создать · 16 Список  · 17 Принять   · 18 Отменить"},
         {"Алгоритмы", "19 Очередь FEFO        · 20 Распределение партии"},
         {"Сеанс", "21 Отменить действие   · 22 Повторить\n23 Дата учёта · 24 Показать меню · 0 Выход"}});
    print_message(out, Tone::Info,
                  "Дробные числа: только точка. :q — отмена команды. EOF — выход.\n"
                  "Для буквального значения :q введите \\:q.");
}

void printSessionMenu(std::ostream& out)
{
    print_message(out, Tone::Info, "Сеанс: 21 Отмена · 22 Повтор · 23 Дата · 24 Меню · 0 Выход");
}

std::string_view getCommandName(int command)
{
    if (command < 0 || command >= static_cast<int>(commands.size()))
    {
        throw exceptions::InputException(exceptions::InvalidArgument, "Неизвестная команда");
    }
    return commands[static_cast<std::size_t>(command)];
}
} // namespace warehouse::console

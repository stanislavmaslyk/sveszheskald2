#include "warehouse/console/ConsoleApp.hpp"
#include "warehouse/core/ProductFactory.hpp"
#include "warehouse/validation/InputValidator.hpp"
#include <algorithm>
#include <limits>

namespace warehouse::console
{
core::ProductRecord ConsoleApp::read_product(core::ProductRecord record)
{
    if (!record.sku.empty())
    {
        print_message(out_, Tone::Info, "Текущая карточка: " + record.sku + " · " + record.name);
        print_table(
            out_, {{"Поле", 24}, {"Текущее значение", 47}},
            {{"Тип / категория / единица", std::to_string(int(record.storage_type)) + " / " +
                                               std::to_string(int(record.category)) + " / " +
                                               std::to_string(int(record.unit))},
             {"Цена / минимум",
              format_number(record.price_byn, 2, false) + " BYN / " + format_number(record.min_threshold)},
             {"Условия хранения", core::make_product(record)->get_storage_conditions()},
             {"Акцизная марка", record.storage_type == core::StorageTypeTag::ExciseAlcohol
                                    ? (record.excise_stamp.empty() ? "Без марки" : record.excise_stamp)
                                    : "Не применяется"}});
        print_message(
            out_, Tone::Info,
            "Название и минимум: Enter оставляет прежнее. Остальные поля вводятся заново; :q — отмена.");
    }
    while (record.sku.empty())
    {
        const auto code = input_.read_text("Артикул (без пробелов)", 80);
        try
        {
            validation::InputValidator::validate_identifier(code);
            require(!service_.get_state().catalog.contains(code), "Артикул уже занят. Выберите новый");
            record.sku = code;
        }
        catch (const exceptions::InputException& error)
        {
            input_.report_error(error);
        }
    }
    while (true)
    {
        record.name = input_.read_text("Название товара", 200, record.name);
        out_ << "\nХранение: 1 охлаждение, 2 заморозка, 3 сухой склад, 4 алкоголь\n";
        record.storage_type = core::StorageTypeTag(input_.read_integer("Тип хранения", 1, 4));
        out_ << '\n';
        for (int i = 1; i <= 12; ++i)
        {
            out_ << i << " — " << core::to_string(core::GroceryCategory(i)) << '\n';
        }
        record.category = core::GroceryCategory(input_.read_integer("Категория", 1, 12));
        out_ << "\nЕдиница: 1 шт, 2 кг, 3 л\n";
        record.unit = core::UnitOfMeasure(input_.read_integer("Единица", 1, 3));
        record.price_byn = input_.read_price("Цена, BYN (2 дробных знака)");
        record.min_threshold =
            input_.read_amount("Минимальный остаток", record.unit, true, record.min_threshold);
        read_storage_properties(record);
        try
        {
            (void)core::make_product(record);
            return record;
        }
        catch (const exceptions::InputException& error)
        {
            input_.report_error(error);
            out_ << "Повторите поля карточки; артикул и название сохранены. :q — отмена.\n";
        }
    }
}

void ConsoleApp::read_storage_properties(core::ProductRecord& record)
{
    // При смене типа не переносим не относящиеся к нему свойства старой карточки.
    record.min_temperature_c = 0;
    record.max_temperature_c = 0;
    record.shrinkage_percent = 0;
    record.defrost_minutes = 0;
    record.max_humidity_percent = 0;
    record.units_per_box = 0;
    record.strength_percent = 0;
    record.container_volume_l = 0;
    record.excise_stamp.clear();
    switch (record.storage_type)
    {
    case core::StorageTypeTag::Chilled:
        record.min_temperature_c = input_.read_number("Температура от, °C", -273.15, 1000);
        record.max_temperature_c = input_.read_number("Температура до, °C", -273.15, 1000);
        record.shrinkage_percent = input_.read_number("Усушка, %", 0, 100);
        break;
    case core::StorageTypeTag::Frozen:
        record.max_temperature_c = input_.read_number("Температура заморозки, °C", -273.15, 0);
        record.defrost_minutes =
            int(input_.read_integer("Дефростация, целые минуты", 0, std::numeric_limits<int>::max()));
        break;
    case core::StorageTypeTag::DryShelf:
        record.max_humidity_percent = input_.read_number("Максимальная влажность, %", 0, 100);
        record.units_per_box = input_.read_number("Единиц в коробе", .000001, 1e7);
        break;
    case core::StorageTypeTag::ExciseAlcohol:
        record.strength_percent = input_.read_number("Крепость, %", 0, 100);
        record.container_volume_l = input_.read_number("Объём тары, л", .000001, 1e7);
        record.excise_stamp = input_.read_text("Акцизная марка (Enter — без марки)", 200, {}, true);
        break;
    default:
        throw exceptions::InputException(exceptions::UnknownType, "Неизвестный тип хранения");
    }
}

void ConsoleApp::show_catalog()
{
    std::vector<core::ProductRecord> records;
    for (const auto& [id, record] : service_.get_state().catalog)
    {
        records.push_back(record);
    }
    std::ranges::sort(records, {}, &core::ProductRecord::name); // Алгоритм STL: порядок по имени в UTF-8.
    std::vector<Cells> rows;
    for (const auto& record : records)
    {
        const auto item = core::make_product(record);
        rows.push_back({record.sku + "\n" + record.name,
                        std::string(core::to_string(record.category)) + "\n" + item->get_storage_conditions(),
                        format_number(record.price_byn, 2, false) + " BYN/" +
                            std::string(core::to_string(record.unit)) +
                            "\nПорог: " + format_number(record.min_threshold)});
    }
    print_table(out_, {{"Артикул / наименование", 26}, {"Категория / хранение", 26}, {"Цена / минимум", 16}},
                rows);
}

void ConsoleApp::handle_product_command(int command)
{
    if (command == 5)
    {
        show_catalog();
        return;
    }
    if (command == 6)
    {
        const auto id = select_warehouse();
        show_catalog();
        print_message(out_, Tone::Info,
                      "Создаётся новая общая карточка. Для существующего артикула используйте приёмку (10).");
        const auto record = read_product();
        const auto quantity = input_.read_amount("Исходный остаток", record.unit, true, 0);
        const auto expiry = input_.read_date("Годен по включительно", service_.get_today());
        service_.add_product(record, id, quantity, expiry);
        report_saved();
        return;
    }
    const auto code = select_product();
    show_product_stock(code);
    if (command == 7)
    {
        report_saved(service_.edit_product(code, read_product(service_.get_state().catalog.at(code))));
    }
    else if (input_.confirm(
                 "Удалить общую карточку на всех складах? Остатки, продажи и заявки запрещают удаление."))
    {
        service_.remove_product(code);
        report_saved();
    }
}
} // namespace warehouse::console

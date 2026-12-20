#include "warehouse/console/ConsoleApp.hpp"
#include "warehouse/console/ProductInput.hpp"
#include "warehouse/core/Money.hpp"
#include "warehouse/core/ProductFactory.hpp"
#include <utility>

namespace warehouse::console
{
void ConsoleApp::show_stock(const std::string& id, int filter)
{
    const auto& selected_warehouse = service_.get_state().warehouses.at(id);
    std::vector<Cells> rows;
    std::optional<core::Money> value{core::Money{}};
    auto products = service_.get_stock_stack(id);
    while (!products.empty())
    {
        auto item = std::move(products.top());
        products.pop();
        const std::string code(item->get_sku());
        const auto& stock = selected_warehouse.stock.at(code);
        const bool expired = stock.quantity > 0 && stock.expiry < service_.get_today();
        if ((filter == 1 && stock.quantity != 0) || (filter == 2 && !item->is_deficit()) ||
            (filter == 3 && !expired) || (filter == 4 && stock.sold == 0))
        {
            continue;
        }
        if (value)
        {
            try
            {
                *value += core::Money::from_byn(item->calculate_conditioned_value());
            }
            catch (const exceptions::InputException&)
            {
                // Ограничение денежного итога не должно скрывать допустимые количества.
                value.reset();
            }
        }
        const std::string status = stock.quantity == 0  ? "Нулевой остаток"
                                   : expired            ? "ПРОСРОЧЕН"
                                   : !item->can_sell()  ? "Продажа запрещена"
                                   : item->is_deficit() ? "Дефицит"
                                                        : "В наличии";
        const auto unit = std::string(core::to_string(item->get_unit()));
        rows.push_back({code + "\n" + std::string(item->get_name()),
                        format_number(item->get_quantity()) + " " + unit,
                        format_number(stock.sold) + " " + unit, stock.expiry.to_string() + "\n" + status});
    }
    print_table(out_,
                {{"Артикул / наименование", 24}, {"Остаток", 12}, {"Продано", 12}, {"Годен по / статус", 17}},
                rows);
    out_ << "\nПоказано: " << rows.size() << '\n';
    if (value)
    {
        out_ << "Стоимость годных показанных остатков: " << format_number(value->get_byn(), 2, false)
             << " BYN\n";
    }
    else
    {
        print_message(out_, Tone::Warning,
                      "Стоимость превышает безопасный денежный предел. Количества показаны полностью.");
    }
    if (rows.empty())
    {
        print_message(out_, Tone::Info, "Измените фильтр или выполните приёмку.");
    }
}

void ConsoleApp::handle_stock_command(int command)
{
    const auto id = select_warehouse();
    if (command == 9)
    {
        out_ << "\nФильтр: 0 все позиции, 1 нулевые, 2 дефицит, 3 просроченные, 4 продажи\n";
        show_stock(id, int(input_.readInt("Фильтр", 0, 4)));
        return;
    }
    const auto code = select_product(id, command != 10);
    const auto unit = service_.get_state().catalog.at(code).unit;
    const auto& positions = service_.get_state().warehouses.at(id).stock;
    if (command == 11 || command == 12)
    {
        require(
            core::make_product(make_stock_record(service_.get_state().catalog.at(code), positions.at(code),
                                                 service_.get_today()))
                ->can_sell(),
            "Отгрузка недоступна: проверьте остаток, срок годности и акцизную марку в показанной позиции");
        print_message(out_, Tone::Info,
                      "Доступно к отгрузке: " + format_number(positions.at(code).quantity) + " " +
                          std::string(core::to_string(unit)));
    }
    if (command == 14)
    {
        require(positions.at(code).quantity > 0 && positions.at(code).expiry < service_.get_today(),
                "Списать можно только просроченную ненулевую партию. См. остатки с фильтром 3 (9)");
        if (input_.confirm(
                "Списать всю просроченную партию? Продажи не увеличатся; стоимость попадёт в убыток."))
        {
            service_.write_off(id, code);
            report_saved();
        }
        return;
    }
    if (command == 13)
    {
        print_message(out_, Tone::Info, "Введите новый итоговый остаток, не разницу. Продажи не изменятся.");
    }
    const auto amount = readAmount(input_, "Количество", unit, command == 13, command == 13 ? 0 : 1);
    switch (command)
    {
    case 11:
        service_.sell(id, code, amount);
        report_saved();
        break;
    case 12:
    {
        out_ << "\nВыберите склад-получатель:\n";
        const auto target = select_warehouse(id);
        show_position(target, code);
        print_message(out_, Tone::Info,
                      "Партия источника: " + positions.at(code).expiry.to_string() +
                          ". У получателя не должно быть другой ненулевой партии.");
        service_.transfer(id, target, code, amount);
        report_saved();
        break;
    }
    case 10:
    case 13:
    {
        print_message(
            out_, Tone::Info,
            command == 10
                ? "При ненулевом остатке дата должна совпадать с текущей партией. Просрочку принимать нельзя."
                : "Корректировка не должна создавать или увеличивать просроченный остаток.");
        const auto expiry = input_.readDate("Годен по включительно", service_.get_today());
        if (command == 10)
        {
            service_.receive(id, code, amount, expiry);
            report_saved();
        }
        else if (input_.confirm("Корректировка заменит остаток без изменения продаж. Продолжить?"))
        {
            report_saved(service_.correct_stock(id, code, amount, expiry));
        }
        break;
    }
    default:
        throw exceptions::InputException(exceptions::InvalidArgument, "Неизвестная операция с остатком");
    }
}

} // namespace warehouse::console

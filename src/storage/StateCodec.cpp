#include "warehouse/storage/StateCodec.hpp"
#include "warehouse/core/Inventory.hpp"
#include "warehouse/exceptions/FileException.hpp"
#include "warehouse/storage/StorageNames.hpp"
#include "warehouse/storage/TextFile.hpp"
#include "warehouse/validation/NumberParser.hpp"
#include "warehouse/validation/Text.hpp"
#include <charconv>
#include <cmath>
#include <limits>
#include <set>

namespace warehouse::storage
{
namespace
{
std::string format_real(double value)
{
    char buffer[64];
    // max_digits10 позволяет после чтения восстановить то же double, а не округлённое экранное число.
    const auto [end, error] =
        std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::general,
                      std::numeric_limits<double>::max_digits10);
    exceptions::require_file(error == std::errc{}, "Не удалось записать число");
    return {buffer, end};
}

double parse_real(const std::string& value)
{
    return validation::parse_real(value, -std::numeric_limits<double>::max(),
                                  std::numeric_limits<double>::max());
}

int parse_integer(const std::string& value, int maximum)
{
    return int(validation::parse_integer(value, 0, maximum));
}

void require_columns(const Row& row, std::size_t count)
{
    exceptions::require_file(row.size() == count, "Неверное число полей");
}

void validate_file_id(const std::string& id)
{
    const auto number = validation::parse_integer(id, 1, std::numeric_limits<long long>::max());
    exceptions::require_file(std::to_string(number) == id, "Неверный ID файла");
}

// Четыре колонки старого CATALOG остаются на прежних местах.
// Универсальные позиции существуют только на границе файлового формата.
Row storage_columns(const core::ProductRecord& record)
{
    using core::StorageTypeTag;
    switch (record.storage_type)
    {
    case StorageTypeTag::Chilled:
        return {format_real(record.min_temperature_c),
                format_real(record.max_temperature_c),
                format_real(record.shrinkage_percent),
                {}};
    case StorageTypeTag::Frozen:
        return {format_real(record.max_temperature_c), std::to_string(record.defrost_minutes), "0", {}};
    case StorageTypeTag::DryShelf:
        return {format_real(record.max_humidity_percent), format_real(record.units_per_box), "0", {}};
    case StorageTypeTag::ExciseAlcohol:
        return {format_real(record.strength_percent), format_real(record.container_volume_l), "0",
                record.excise_stamp};
    }
    throw exceptions::FileException(exceptions::FileFormat, "Неизвестный тип хранения");
}

void read_storage_columns(core::ProductRecord& record, const Row& row)
{
    using core::StorageTypeTag;
    const double first = parse_real(row[7]), second = parse_real(row[8]), third = parse_real(row[9]);
    validation::validate_text(row[10], 200, true);
    switch (record.storage_type)
    {
    case StorageTypeTag::Chilled:
        record.min_temperature_c = first;
        record.max_temperature_c = second;
        record.shrinkage_percent = third;
        break;
    case StorageTypeTag::Frozen:
        record.max_temperature_c = first;
        // Старый формат записывал минуты как double: проверяем ДО преобразования к int.
        exceptions::require(second >= 0 && second <= std::numeric_limits<int>::max() &&
                                std::trunc(second) == second,
                            "Дефростация — целые неотрицательные минуты");
        record.defrost_minutes = static_cast<int>(second);
        break;
    case StorageTypeTag::DryShelf:
        record.max_humidity_percent = first;
        record.units_per_box = second;
        break;
    case StorageTypeTag::ExciseAlcohol:
        record.strength_percent = first;
        record.container_volume_l = second;
        record.excise_stamp = row[10];
        break;
    default:
        throw exceptions::FileException(exceptions::FileFormat, "Неизвестный тип хранения");
    }
}
} // namespace

void write_state(const std::filesystem::path& directory, const State& state)
{
    Rows index{{std::to_string(state.next_id)}}, catalog, orders, sales;
    for (const auto& [sku, record] : state.catalog)
    {
        Row row{sku,
                record.name,
                std::to_string(int(record.storage_type)),
                std::to_string(int(record.category)),
                std::to_string(int(record.unit)),
                format_real(record.price_byn),
                format_real(record.min_threshold)};
        const auto properties = storage_columns(record);
        row.insert(row.end(), properties.begin(), properties.end());
        catalog.push_back(std::move(row));
    }
    for (const auto& [id, warehouse] : state.warehouses)
    {
        index.push_back({id});
        Rows rows{{id, warehouse.name, warehouse.responsible, format_real(warehouse.loss)}};
        for (const auto& [sku, stock] : warehouse.stock)
        {
            rows.push_back({sku, format_real(stock.quantity), stock.expiry.to_string()});
            if (stock.sold > 0)
            {
                sales.push_back({id, sku, format_real(stock.sold)});
            }
        }
        write_rows(directory / names::warehouse_file(id), "WAREHOUSE", rows);
    }
    for (const auto& order : state.orders)
    {
        orders.push_back({order.id, order.warehouse, order.sku, order.supplier, format_real(order.quantity),
                          std::to_string(int(order.status))});
    }
    write_rows(directory / names::product_catalog, "CATALOG", catalog);
    write_rows(directory / names::sales, "SALES", sales);
    write_rows(directory / names::supplier_orders, "ORDERS", orders);
    write_rows(directory / names::warehouse_registry, "INDEX", index);
}

State read_state(const std::filesystem::path& directory)
{
    using namespace exceptions;
    try
    {
        State state;
        // Схему имён выбираем по реестру всего снимка, а не подбираем каждый отсутствующий файл отдельно.
        const bool legacy = std::filesystem::exists(directory / "index.txt");
        require_file(!legacy || !std::filesystem::exists(directory / names::warehouse_registry),
                     "Снимок содержит оба варианта реестра");
        const auto file = [&](const std::filesystem::path& current, const char* old)
        {
            return directory / (legacy ? std::filesystem::path(old) : current);
        };
        const auto index = read_rows(file(names::warehouse_registry, "index.txt"), "INDEX", 1001);
        require_file(!index.empty(), "Нет счётчика базы");
        require_columns(index.front(), 1);
        state.next_id = static_cast<unsigned long long>(
            validation::parse_integer(index.front()[0], 1, std::numeric_limits<long long>::max()));
        for (const auto& row : read_rows(file(names::product_catalog, "catalog.txt"), "CATALOG", 10000))
        {
            require_columns(row, 11);
            core::ProductRecord record;
            record.sku = row[0];
            record.name = row[1];
            record.storage_type = core::StorageTypeTag(parse_integer(row[2], 4));
            record.category = core::GroceryCategory(parse_integer(row[3], 12));
            record.unit = core::UnitOfMeasure(parse_integer(row[4], 3));
            record.price_byn = parse_real(row[5]);
            record.min_threshold = parse_real(row[6]);
            read_storage_columns(record, row);
            require_file(state.catalog.emplace(record.sku, record).second, "Повтор артикула каталога");
        }
        for (std::size_t i = 1; i < index.size(); ++i)
        {
            require_columns(index[i], 1);
            const auto& id = index[i][0];
            // ID проверяется до построения пути: содержимое реестра не должно задавать произвольное имя
            // файла.
            validate_file_id(id);
            const auto rows = read_rows(
                directory / (legacy ? std::filesystem::path(id + ".txt") : names::warehouse_file(id)),
                "WAREHOUSE", 10001);
            require_file(!rows.empty(), "Пустой файл склада");
            require_columns(rows[0], 4);
            Warehouse warehouse{id, rows[0][1], rows[0][2], {}, parse_real(rows[0][3])};
            require_file(rows[0][0] == id, "Нарушена связь файла склада");
            for (std::size_t j = 1; j < rows.size(); ++j)
            {
                const auto& row = rows[j];
                require_columns(row, 3);
                require_file(
                    warehouse.stock.emplace(row[0], Stock{parse_real(row[1]), 0, core::Date::parse(row[2])})
                        .second,
                    "Повтор артикула склада");
            }
            require_file(state.warehouses.emplace(id, std::move(warehouse)).second, "Повтор склада");
        }
        std::set<std::pair<std::string, std::string>> keys;
        for (const auto& row : read_rows(file(names::sales, "sales.txt"), "SALES", 10000000))
        {
            require_columns(row, 3);
            require_file(state.warehouses.contains(row[0]) &&
                             state.warehouses.at(row[0]).stock.contains(row[1]) &&
                             keys.emplace(row[0], row[1]).second,
                         "Неверная связь продаж");
            state.warehouses.at(row[0]).stock.at(row[1]).sold = parse_real(row[2]);
        }
        for (const auto& row : read_rows(file(names::supplier_orders, "orders.txt"), "ORDERS", 100000))
        {
            require_columns(row, 6);
            state.orders.push_back(
                {row[0], row[1], row[2], row[3], parse_real(row[4]), OrderStatus(parse_integer(row[5], 2))});
        }
        // После разбора отдельных файлов проверяем общие связи, уникальность ID и предметные ограничения.
        validate_state(state);
        return state;
    }
    catch (const InputException& error)
    {
        throw FileException(FileFormat, error.what(), path_text(directory), "validate file data");
    }
    catch (const FileException& error)
    {
        if (!error.get_path().empty())
        {
            throw;
        }
        throw FileException(error.get_code(), error.what(), path_text(directory), "decode");
    }
}
} // namespace warehouse::storage

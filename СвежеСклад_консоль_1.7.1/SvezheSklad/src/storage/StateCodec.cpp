#include "warehouse/storage/StateCodec.hpp"
#include "warehouse/core/Inventory.hpp"
#include "warehouse/exceptions/FileException.hpp"
#include "warehouse/storage/File.hpp"
#include "warehouse/storage/StorageNames.hpp"
#include "warehouse/validation/TextValidator.hpp"
#include <charconv>
#include <cmath>
#include <limits>
#include <set>

namespace warehouse::storage
{
std::string StateCodec::format_real(double value)
{
    char buffer[64];
    // max_digits10 позволяет после чтения восстановить то же double, а не округлённое экранное число.
    const auto [end, error] =
        std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::general,
                      std::numeric_limits<double>::max_digits10);
    exceptions::require_file(error == std::errc{}, "Не удалось записать число");
    return {buffer, end};
}

double StateCodec::readDouble(const std::string& value)
{
    double number = 0;
    const char* begin = value.data();
    const char* end = begin + value.size();
    const auto result = std::from_chars(begin, end, number);
    exceptions::require_file(!value.empty() && result.ec == std::errc{} && result.ptr == end &&
                                 std::isfinite(number),
                             "Неверное дробное число в файле");
    return number;
}

long long StateCodec::readInt(const std::string& value, long long maximum)
{
    long long number = 0;
    const char* begin = value.data();
    const char* end = begin + value.size();
    const auto result = std::from_chars(begin, end, number);
    exceptions::require_file(!value.empty() && result.ec == std::errc{} && result.ptr == end && number >= 0 &&
                                 number <= maximum,
                             "Неверное целое число в файле");
    return number;
}

void StateCodec::require_columns(const Row& row, std::size_t count)
{
    exceptions::require_file(row.size() == count, "Неверное число полей");
}

void StateCodec::validate_file_id(const std::string& id)
{
    const auto number = readInt(id, std::numeric_limits<long long>::max());
    exceptions::require_file(number > 0 && std::to_string(number) == id, "Неверный ID файла");
}

// Четыре поля условий хранения в CATALOG зависят от типа товара.
Row StateCodec::storage_columns(const core::ProductRecord& record)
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

void StateCodec::read_storage_columns(core::ProductRecord& record, const Row& row)
{
    using core::StorageTypeTag;
    const double first = readDouble(row[7]), second = readDouble(row[8]), third = readDouble(row[9]);
    validation::TextValidator::checkText(row[10], 200, true);
    switch (record.storage_type)
    {
    case StorageTypeTag::Chilled:
        record.min_temperature_c = first;
        record.max_temperature_c = second;
        record.shrinkage_percent = third;
        break;
    case StorageTypeTag::Frozen:
        record.max_temperature_c = first;
        // В файле минуты записаны как дробное число: проверяем целую часть и границы до приведения к int.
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

StateCodec::StateCodec(const File& file) : file_(file)
{
}

std::filesystem::path StateCodec::file_path(const std::filesystem::path& directory,
                                            std::filesystem::path name) const
{
    name.replace_extension(file_.get_extension());
    return directory / name;
}

void StateCodec::write_state(const std::filesystem::path& directory, const State& state) const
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
        file_.write(file_path(directory, names::warehouse_file(id)), "WAREHOUSE", rows);
    }
    for (const auto& order : state.orders)
    {
        orders.push_back({order.id, order.warehouse, order.sku, order.supplier, format_real(order.quantity),
                          std::to_string(int(order.status))});
    }
    file_.write(file_path(directory, names::product_catalog), "CATALOG", catalog);
    file_.write(file_path(directory, names::sales), "SALES", sales);
    file_.write(file_path(directory, names::supplier_orders), "ORDERS", orders);
    file_.write(file_path(directory, names::warehouse_registry), "INDEX", index);
}

void StateCodec::read_catalog(const std::filesystem::path& path, State& state) const
{
    using namespace exceptions;
    for (const auto& row : file_.read(path, "CATALOG", 10000))
    {
        require_columns(row, 11);
        core::ProductRecord record;
        record.sku = row[0];
        record.name = row[1];
        record.storage_type = core::StorageTypeTag(readInt(row[2], 4));
        record.category = core::GroceryCategory(readInt(row[3], 12));
        record.unit = core::UnitOfMeasure(readInt(row[4], 3));
        record.price_byn = readDouble(row[5]);
        record.min_threshold = readDouble(row[6]);
        read_storage_columns(record, row);
        require_file(state.catalog.emplace(record.sku, record).second, "Повтор артикула каталога");
    }
}

void StateCodec::read_sales(const std::filesystem::path& path, State& state) const
{
    using namespace exceptions;
    std::set<std::pair<std::string, std::string>> keys;
    for (const auto& row : file_.read(path, "SALES", 10000000))
    {
        require_columns(row, 3);
        require_file(state.warehouses.contains(row[0]) &&
                         state.warehouses.at(row[0]).stock.contains(row[1]) &&
                         keys.emplace(row[0], row[1]).second,
                     "Неверная связь продаж");
        state.warehouses.at(row[0]).stock.at(row[1]).sold = readDouble(row[2]);
    }
}

void StateCodec::read_orders(const std::filesystem::path& path, State& state) const
{
    using namespace exceptions;
    for (const auto& row : file_.read(path, "ORDERS", 100000))
    {
        require_columns(row, 6);
        state.orders.push_back(
            {row[0], row[1], row[2], row[3], readDouble(row[4]), OrderStatus(readInt(row[5], 2))});
    }
}

Warehouse StateCodec::read_warehouse(const std::filesystem::path& path, const std::string& id) const
{
    using namespace exceptions;
    const auto rows = file_.read(path, "WAREHOUSE", 10001);
    require_file(!rows.empty(), "Пустой файл склада");
    require_columns(rows[0], 4);
    Warehouse warehouse{id, rows[0][1], rows[0][2], {}, readDouble(rows[0][3])};
    require_file(rows[0][0] == id, "Нарушена связь файла склада");
    for (std::size_t j = 1; j < rows.size(); ++j)
    {
        const auto& row = rows[j];
        require_columns(row, 3);
        require_file(
            warehouse.stock.emplace(row[0], Stock{readDouble(row[1]), 0, core::Date::parse(row[2])}).second,
            "Повтор артикула склада");
    }
    return warehouse;
}

State StateCodec::read_state(const std::filesystem::path& directory) const
{
    using namespace exceptions;
    try
    {
        State state;
        // Схему имён выбираем по реестру всего снимка, а не подбираем каждый отсутствующий файл отдельно.
        const bool legacy =
            file_.get_extension() == ".txt" && std::filesystem::exists(directory / "index.txt");
        require_file(!legacy || !std::filesystem::exists(file_path(directory, names::warehouse_registry)),
                     "Снимок содержит оба варианта реестра");
        const auto file = [&](const std::filesystem::path& current, const char* old)
        {
            return legacy ? directory / old : file_path(directory, current);
        };
        const auto index = file_.read(file(names::warehouse_registry, "index.txt"), "INDEX", 1001);
        require_file(!index.empty(), "Нет счётчика базы");
        require_columns(index.front(), 1);
        state.next_id =
            static_cast<unsigned long long>(readInt(index.front()[0], std::numeric_limits<long long>::max()));
        read_catalog(file(names::product_catalog, "catalog.txt"), state);
        for (std::size_t i = 1; i < index.size(); ++i)
        {
            require_columns(index[i], 1);
            const auto& id = index[i][0];
            // ID проверяется до построения пути: содержимое реестра не должно задавать произвольное имя
            // файла.
            validate_file_id(id);
            auto warehouse = read_warehouse(
                legacy ? directory / (id + ".txt") : file_path(directory, names::warehouse_file(id)), id);
            require_file(state.warehouses.emplace(id, std::move(warehouse)).second, "Повтор склада");
        }
        read_sales(file(names::sales, "sales.txt"), state);
        read_orders(file(names::supplier_orders, "orders.txt"), state);
        // После разбора отдельных файлов проверяем общие связи, уникальность ID и предметные ограничения.
        validate_state(state);
        return state;
    }
    catch (const InputException& error)
    {
        throw FileException(FileFormat, error.what(), File::path_text(directory), "validate file data");
    }
    catch (const FileException& error)
    {
        if (!error.get_path().empty())
        {
            throw;
        }
        throw FileException(error.get_code(), error.what(), File::path_text(directory), "decode");
    }
}
} // namespace warehouse::storage

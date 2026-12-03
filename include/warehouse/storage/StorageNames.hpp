#pragma once
#include <filesystem>
#include <string>

namespace warehouse::storage::names
{
// UTF-8 литералы корректно преобразуются и в native wide-пути Windows.
inline constexpr auto database_directory = u8"Данные_СвежеСклад";
inline constexpr auto snapshots_directory = u8"Снимки_базы";
inline constexpr auto lock_directory = u8"Блокировка_базы";
inline constexpr auto pending_directory = u8"Незавершённое_сохранение";
inline constexpr auto snapshot_prefix = u8"Снимок_";
inline constexpr auto warehouse_registry = u8"Реестр_складов.txt";
inline constexpr auto product_catalog = u8"Каталог_товаров.txt";
inline constexpr auto sales = u8"Продажи.txt";
inline constexpr auto supplier_orders = u8"Заявки_поставщикам.txt";

inline std::filesystem::path warehouse_file(const std::string& id)
{
    std::filesystem::path name(u8"Склад_");
    name += id;
    name += ".txt";
    return name;
}

inline std::filesystem::path snapshot_directory(unsigned long long number)
{
    std::filesystem::path name(snapshot_prefix);
    name += std::to_string(number);
    return name;
}
} // namespace warehouse::storage::names

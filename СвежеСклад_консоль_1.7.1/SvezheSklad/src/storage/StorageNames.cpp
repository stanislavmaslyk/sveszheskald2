#include "warehouse/storage/StorageNames.hpp"

namespace warehouse::storage::names
{
std::filesystem::path warehouse_file(const std::string& id)
{
    std::filesystem::path name(u8"Склад_");
    name += id;
    name += ".txt";
    return name;
}

std::filesystem::path snapshot_directory(unsigned long long number)
{
    std::filesystem::path name(snapshot_prefix);
    name += std::to_string(number);
    return name;
}
} // namespace warehouse::storage::names

#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace warehouse::storage
{
using Row = std::vector<std::string>;
using Rows = std::vector<Row>;
Rows read_rows(const std::filesystem::path& path, const std::string& kind, std::size_t maximum);
void write_rows(const std::filesystem::path& path, const std::string& kind, const Rows& rows);
std::string path_text(const std::filesystem::path& path);
} // namespace warehouse::storage

#pragma once
#include "warehouse/core/State.hpp"
#include "warehouse/storage/File.hpp"

namespace warehouse::storage
{
// Не владеет File: вызывающий сохраняет формат живым на время преобразования.
class StateCodec
{
private:
    const File& file_;
    static std::string format_real(double value);
    static double parse_real(const std::string& value);
    static int parse_integer(const std::string& value, int maximum);
    static void require_columns(const Row& row, std::size_t count);
    static void validate_file_id(const std::string& id);
    static Row storage_columns(const core::ProductRecord& record);
    static void read_storage_columns(core::ProductRecord& record, const Row& row);
    void read_catalog(const std::filesystem::path& path, State& state) const;
    Warehouse read_warehouse(const std::filesystem::path& path, const std::string& id) const;
    void read_sales(const std::filesystem::path& path, State& state) const;
    void read_orders(const std::filesystem::path& path, State& state) const;
    std::filesystem::path file_path(const std::filesystem::path& directory, std::filesystem::path name) const;

public:
    explicit StateCodec(const File& file);
    StateCodec(const File&&) = delete;
    void write_state(const std::filesystem::path& directory, const State& state) const;
    State read_state(const std::filesystem::path& directory) const;
};
} // namespace warehouse::storage

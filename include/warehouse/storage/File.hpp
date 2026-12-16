#pragma once
#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace warehouse::storage
{
// Пустая таблица допустима; каждая запись содержит хотя бы одно поле.
using Row = std::vector<std::string>;
using Rows = std::vector<Row>;
enum class StorageFormat
{
    Automatic,
    Text,
    Binary
};

class File
{
protected:
    static constexpr std::uintmax_t maximum_bytes = 32 * 1024 * 1024;
    static constexpr std::size_t maximum_line = 8192;

public:
    virtual ~File() = default;
    virtual Rows read(const std::filesystem::path& path, const std::string& kind,
                      std::size_t maximum) const = 0;
    virtual void write(const std::filesystem::path& path, const std::string& kind,
                       const Rows& rows) const = 0;
    virtual std::string_view get_extension() const noexcept = 0;
    static std::string path_text(const std::filesystem::path& path);
};
} // namespace warehouse::storage

#pragma once
#include "warehouse/storage/File.hpp"

namespace warehouse::storage
{
class BinaryFile final : public File
{
public:
    Rows read(const std::filesystem::path& path, const std::string& kind, std::size_t maximum) const override;
    void write(const std::filesystem::path& path, const std::string& kind, const Rows& rows) const override;
    std::string_view get_extension() const noexcept override;
};
} // namespace warehouse::storage

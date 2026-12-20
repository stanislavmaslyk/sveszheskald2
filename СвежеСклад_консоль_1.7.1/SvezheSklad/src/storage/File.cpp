#include "warehouse/storage/File.hpp"

namespace warehouse::storage
{
std::string File::path_text(const std::filesystem::path& path)
{
    const auto utf8 = path.u8string();
    return {reinterpret_cast<const char*>(utf8.data()), utf8.size()};
}

} // namespace warehouse::storage

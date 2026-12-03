#pragma once
#include "warehouse/exceptions/AppException.hpp"

namespace warehouse::exceptions
{
class FileException final : public AppException
{
    std::string path_, operation_;

public:
    FileException(int code, const std::string& message, std::string path = {}, std::string operation = {});
    const std::string& get_path() const noexcept;
    const std::string& get_operation() const noexcept;
};

inline void require_file(bool condition, const char* message)
{
    if (!condition)
    {
        throw FileException(FileFormat, message, {}, "codec");
    }
}
} // namespace warehouse::exceptions

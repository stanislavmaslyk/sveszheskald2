#include "warehouse/exceptions/FileException.hpp"
#include <utility>

namespace warehouse::exceptions
{
FileException::FileException(int code, const std::string& message, std::string path, std::string operation)
    : AppException(code, message), path_(std::move(path)), operation_(std::move(operation))
{
}

const std::string& FileException::get_path() const noexcept
{
    return path_;
}

const std::string& FileException::get_operation() const noexcept
{
    return operation_;
}

void require_file(bool condition, const char* message)
{
    if (!condition)
    {
        throw FileException(FileFormat, message, {}, "codec");
    }
}

void FileException::print(std::ostream& out) const
{
    AppException::print(out);
    if (!path_.empty())
    {
        out << "\n    Файл/папка: " << path_;
    }
    if (!operation_.empty())
    {
        out << "\n    Операция: " << operation_;
    }
}
} // namespace warehouse::exceptions

#include "warehouse/storage/BinaryFile.hpp"
#include "warehouse/exceptions/FileException.hpp"
#include <cstdint>
#include <fstream>
#include <limits>

namespace warehouse::storage
{
namespace
{
constexpr std::string_view signature = "SVEZHESKLAD_BIN";

// Целые записываются по байтам little-endian, без зависимости от sizeof/выравнивания структур.
void append_integer(std::string& output, std::uint32_t value)
{
    for (unsigned shift = 0; shift < 32; shift += 8)
    {
        output += static_cast<char>((value >> shift) & 0xFF);
    }
}

void append_string(std::string& output, const std::string& value)
{
    append_integer(output, static_cast<std::uint32_t>(value.size()));
    output += value;
}

class BinaryReader
{
private:
    const std::string& bytes_;
    std::size_t position_{};

public:
    explicit BinaryReader(const std::string& bytes) : bytes_(bytes)
    {
    }

    std::size_t remaining() const noexcept
    {
        return bytes_.size() - position_;
    }

    std::uint32_t read_integer()
    {
        exceptions::require_file(remaining() >= 4, "Неполное целое число BIN");
        std::uint32_t value = 0;
        for (unsigned shift = 0; shift < 32; shift += 8)
        {
            value |= std::uint32_t(static_cast<unsigned char>(bytes_[position_++])) << shift;
        }
        return value;
    }

    std::string read_string(std::size_t maximum)
    {
        const auto length = read_integer();
        exceptions::require_file(length <= maximum && length <= remaining(), "Неверная длина поля BIN");
        auto value = bytes_.substr(position_, length);
        position_ += length;
        return value;
    }
};
} // namespace

Rows BinaryFile::read(const std::filesystem::path& path, const std::string& kind, std::size_t maximum) const
{
    using namespace exceptions;
    std::error_code error;
    const auto length = std::filesystem::file_size(path, error);
    if (error)
    {
        throw FileException(FileOpen, "Не удалось определить размер BIN", path_text(path), "file_size");
    }
    if (length > maximum_bytes)
    {
        throw FileException(FileTooLarge, "Файл больше 32 МиБ", path_text(path), "size");
    }
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        throw FileException(FileOpen, "Не удалось открыть BIN", path_text(path), "read");
    }
    std::string bytes(static_cast<std::size_t>(length), '\0');
    if (!file.read(bytes.data(), static_cast<std::streamsize>(bytes.size())) ||
        file.peek() != std::char_traits<char>::eof() || file.bad())
    {
        throw FileException(FileRead, "Неполное чтение или изменение размера BIN", path_text(path), "read");
    }
    try
    {
        BinaryReader reader(bytes);
        require_file(reader.read_string(signature.size()) == signature, "Неизвестная сигнатура BIN");
        require_file(reader.read_integer() == 1, "Неизвестная версия BIN");
        require_file(reader.read_string(32) == kind, "Неверный тип BIN-файла");
        const auto count = reader.read_integer();
        require_file(count <= maximum && count <= reader.remaining() / 4, "Неверное число записей BIN");
        Rows rows;
        for (std::uint32_t i = 0; i < count; ++i)
        {
            const auto fields = reader.read_integer();
            require_file(fields > 0 && fields <= maximum_line + 1 && fields <= reader.remaining() / 4,
                         "Неверное число полей BIN");
            Row row;
            std::size_t line_size = fields - 1;
            for (std::uint32_t j = 0; j < fields; ++j)
            {
                auto value = reader.read_string(maximum_line - line_size);
                line_size += value.size();
                row.push_back(std::move(value));
            }
            rows.push_back(std::move(row));
        }
        require_file(reader.remaining() == 0, "Лишние байты в конце BIN");
        return rows;
    }
    catch (const FileException& exception)
    {
        throw FileException(exception.get_code(), exception.what(), path_text(path), "decode binary");
    }
}

void BinaryFile::write(const std::filesystem::path& path, const std::string& kind, const Rows& rows) const
{
    using namespace exceptions;
    for (const auto& row : rows)
    {
        if (row.empty())
        {
            throw FileException(FileFormat, "Запись файла должна содержать хотя бы одно поле",
                                path_text(path), "write");
        }
    }
    require_file(kind.size() <= 32, "Слишком длинный тип BIN-файла");
    if (rows.size() > std::numeric_limits<std::uint32_t>::max())
    {
        throw FileException(FileTooLarge, "Слишком много записей BIN", path_text(path), "write");
    }
    std::string bytes;
    append_string(bytes, std::string(signature));
    append_integer(bytes, 1);
    append_string(bytes, kind);
    append_integer(bytes, static_cast<std::uint32_t>(rows.size()));
    for (const auto& row : rows)
    {
        std::size_t line_size = row.size() - 1;
        if (line_size > maximum_line)
        {
            throw FileException(FileTooLarge, "Слишком много полей BIN", path_text(path), "write");
        }
        append_integer(bytes, static_cast<std::uint32_t>(row.size()));
        for (const auto& value : row)
        {
            if (value.size() > maximum_line - line_size || bytes.size() + 4 + value.size() > maximum_bytes)
            {
                throw FileException(FileTooLarge, "Превышен лимит файла/строки BIN", path_text(path),
                                    "write");
            }
            line_size += value.size();
            append_string(bytes, value);
        }
        if (bytes.size() > maximum_bytes)
        {
            throw FileException(FileTooLarge, "Файл больше 32 МиБ", path_text(path), "write");
        }
    }
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file)
    {
        throw FileException(FileWrite, "Не удалось открыть BIN для записи", path_text(path), "write");
    }
    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    file.flush();
    if (!file)
    {
        throw FileException(FileWrite, "Ошибка записи BIN", path_text(path), "flush");
    }
    file.close();
    if (!file)
    {
        throw FileException(FileWrite, "Ошибка закрытия BIN", path_text(path), "close");
    }
}

std::string_view BinaryFile::get_extension() const noexcept
{
    return ".bin";
}
} // namespace warehouse::storage

#include "warehouse/storage/TextFile.hpp"
#include "warehouse/exceptions/FileException.hpp"
#include <fstream>

namespace warehouse::storage
{

namespace
{

// Табуляции и переводы строк внутри поля кодируются обратимо, не нарушая структуру строк TXT.
std::string escape(const std::string& text)
{
    std::string result;
    for (char c : text)
    {
        switch (c)
        {
        case '\\':
            result += "\\\\";
            break;
        case '\t':
            result += "\\t";
            break;
        case '\r':
            result += "\\r";
            break;
        case '\n':
            result += "\\n";
            break;
        default:
            result += c;
            break;
        }
    }
    return result;
}

Row split(const std::string& line)
{
    Row fields(1);
    for (std::size_t i = 0; i < line.size(); ++i)
    {
        const char c = line[i];
        if (c == '\t')
        {
            fields.emplace_back();
            continue;
        }
        if (c != '\\')
        {
            fields.back() += c;
            continue;
        }
        exceptions::require_file(++i < line.size(), "Незавершённое экранирование");
        switch (line[i])
        {
        case '\\':
            fields.back() += '\\';
            break;
        case 't':
            fields.back() += '\t';
            break;
        case 'r':
            fields.back() += '\r';
            break;
        case 'n':
            fields.back() += '\n';
            break;
        default:
            throw exceptions::FileException(exceptions::FileFormat, "Неизвестное экранирование");
        }
    }
    return fields;
}
} // namespace

Rows TextFile::read(const std::filesystem::path& path, const std::string& kind, std::size_t maximum) const
{
    using namespace exceptions;
    std::error_code ec;
    const auto size = std::filesystem::file_size(path, ec);
    if (ec)
    {
        throw FileException(FileOpen, "Не удалось определить размер файла", path_text(path), "file_size");
    }
    if (size > maximum_bytes)
    {
        throw FileException(FileTooLarge, "Файл больше 32 МиБ", path_text(path), "size");
    }
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        throw FileException(FileOpen, "Не удалось открыть файл", path_text(path), "read");
    }
    try
    {
        std::string line;
        Rows result;
        std::uintmax_t read = 0;
        while (std::getline(file, line))
        {
            read += line.size() + 1;
            require_file(read <= maximum_bytes + 1 && line.size() <= maximum_line,
                         "Файл или строка слишком велики");
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }
            // Служебная пустая запись отмечает прочитанный заголовок; перед возвратом она удаляется.
            if (result.empty() && line == "SVEZHESKLAD_CONSOLE\t1\t" + kind)
            {
                result.push_back({});
                continue;
            }
            require_file(!result.empty(), "Неизвестный формат/тип/версия файла; база GUI несовместима");
            require_file(result.size() <= maximum, "Слишком много записей файла");
            result.push_back(split(line));
        }
        if (file.bad() || !file.eof())
        {
            throw FileException(FileRead, "Не удалось прочитать файл", path_text(path), "read");
        }
        require_file(!result.empty(), "Пустой файл базы");
        result.erase(result.begin());
        return result;
    }
    catch (const FileException& error)
    {
        if (!error.get_path().empty())
        {
            throw;
        }
        throw FileException(error.get_code(), error.what(), path_text(path), "parse");
    }
}

void TextFile::write(const std::filesystem::path& path, const std::string& kind, const Rows& rows) const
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
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file)
    {
        throw FileException(FileWrite, "Не удалось открыть файл для записи", path_text(path), "write");
    }
    file << "SVEZHESKLAD_CONSOLE\t1\t" << kind << '\n';
    std::uintmax_t total = 64;
    for (const auto& row : rows)
    {
        std::string line;
        bool first = true;
        for (const auto& field : row)
        {
            if (!first)
            {
                line += '\t';
            }
            first = false;
            line += escape(field);
        }
        total += line.size() + 1;
        if (line.size() > maximum_line || total > maximum_bytes)
        {
            throw FileException(FileTooLarge, "Превышен лимит файла/строки", path_text(path), "write");
        }
        file << line << '\n';
    }
    // Проверяем и flush, и close: ошибка записи может обнаружиться лишь при сбросе буфера или закрытии.
    file.flush();
    if (!file)
    {
        throw FileException(FileWrite, "Ошибка записи файла", path_text(path), "flush");
    }
    file.close();
    if (!file)
    {
        throw FileException(FileWrite, "Ошибка закрытия файла", path_text(path), "close");
    }
}

std::string_view TextFile::get_extension() const noexcept
{
    return ".txt";
}
} // namespace warehouse::storage

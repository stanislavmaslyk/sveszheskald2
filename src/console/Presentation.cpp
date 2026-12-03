#include "warehouse/console/Presentation.hpp"
#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace warehouse::console
{
namespace
{
bool use_color(std::ostream& out)
{
    if (std::getenv("NO_COLOR"))
    {
        return false;
    }
    // ANSI-коды нужны только живому терминалу, но не строковому потоку или перенаправленному выводу.
    const bool standard = &out == &std::cout, error = &out == &std::cerr;
    if (!standard && !error)
    {
        return false;
    }
#ifdef _WIN32
    const auto handle = GetStdHandle(standard ? STD_OUTPUT_HANDLE : STD_ERROR_HANDLE);
    DWORD mode{};
    return GetConsoleMode(handle, &mode) && SetConsoleMode(handle, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#else
    const auto* term = std::getenv("TERM");
    return term && std::string_view(term) != "dumb" && isatty(standard ? STDOUT_FILENO : STDERR_FILENO);
#endif
}

// Учёт кириллицы, основных широких CJK/emoji и комбинируемых знаков.
// Полноценный движок Unicode-графем консоли для учебной таблицы не требуется.
std::pair<std::size_t, std::size_t> glyph(std::string_view text)
{
    const auto first = static_cast<unsigned char>(text.front());
    const std::size_t size = std::min<std::size_t>(text.size(), first < 0x80   ? 1u
                                                                : first < 0xE0 ? 2u
                                                                : first < 0xF0 ? 3u
                                                                               : 4u);
    unsigned code = first & (size == 1 ? 0x7F : size == 2 ? 0x1F : size == 3 ? 0x0F : 0x07);
    for (std::size_t i = 1; i < size; ++i)
    {
        code = (code << 6) | (static_cast<unsigned char>(text[i]) & 0x3F);
    }
    const bool combining =
        (code >= 0x300 && code <= 0x36F) || (code >= 0xFE00 && code <= 0xFE0F) || code == 0x200D;
    const bool wide = (code >= 0x1100 && code <= 0x115F) || (code >= 0x2E80 && code <= 0xA4CF) ||
                      (code >= 0xAC00 && code <= 0xD7A3) || (code >= 0xF900 && code <= 0xFAFF) ||
                      (code >= 0xFF01 && code <= 0xFF60) || (code >= 0x1F300 && code <= 0x1FAFF);
    return {size, combining ? 0 : wide ? 2 : 1};
}

Cells wrap(std::string_view text, std::size_t width)
{
    Cells lines(1);
    std::size_t used = 0, last_space = std::string::npos;
    while (!text.empty())
    {
        if (text.front() == '\n')
        {
            lines.emplace_back();
            used = 0;
            last_space = std::string::npos;
            text.remove_prefix(1);
            continue;
        }
        const auto [bytes, cells] = glyph(text);
        if (used + cells > width && used != 0)
        {
            // Слово переносим целиком; длинный артикул делим только между UTF-8 символами.
            const auto tail =
                last_space != std::string::npos && last_space > 0 ? lines.back().substr(last_space + 1) : "";
            if (last_space != std::string::npos && last_space > 0)
            {
                lines.back().erase(last_space);
            }
            lines.push_back(tail);
            used = display_width(tail);
            last_space = std::string::npos;
            if (text.front() == ' ')
            {
                text.remove_prefix(1);
                continue;
            }
        }
        if (text.front() == ' ')
        {
            last_space = lines.back().size();
        }
        lines.back().append(text.substr(0, bytes));
        used += cells;
        text.remove_prefix(bytes);
    }
    return lines;
}

} // namespace

std::size_t display_width(std::string_view text)
{
    std::size_t width = 0;
    while (!text.empty())
    {
        const auto [bytes, cells] = glyph(text);
        width += cells;
        text.remove_prefix(bytes);
    }
    return width;
}

void print_heading(std::ostream& out, std::string_view title)
{
    const bool color = use_color(out);
    out << '\n'
        << (color ? "\033[1;36m" : "") << std::string(78, '=') << '\n'
        << "  " << title << '\n'
        << std::string(78, '=') << (color ? "\033[0m" : "") << '\n';
}

void print_message(std::ostream& out, Tone tone, std::string_view text)
{
    const char* labels[] = {"[i] ", "[OK] ", "[!] ", "[X] "};
    const char* colors[] = {"\033[36m", "\033[32m", "\033[33m", "\033[31m"};
    const auto index = static_cast<std::size_t>(tone);
    const bool color = use_color(out);
    out << '\n' << (color ? colors[index] : "") << labels[index] << (color ? "\033[0m" : "") << text << '\n';
}

std::string format_number(double value, int precision, bool trim)
{
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    auto result = out.str();
    if (trim && result.find('.') != std::string::npos)
    {
        while (result.back() == '0')
        {
            result.pop_back();
        }
        if (result.back() == '.')
        {
            result.pop_back();
        }
    }
    return result;
}

void print_table(std::ostream& out, std::initializer_list<Column> columns, const std::vector<Cells>& rows)
{
    if (columns.size() == 0)
    {
        throw std::invalid_argument("Таблице нужны столбцы");
    }
    for (const auto& column : columns)
    {
        if (column.width < 2 || column.width > 76)
        {
            throw std::invalid_argument("Недопустимая ширина столбца");
        }
    }
    for (const auto& row : rows)
    {
        if (row.size() != columns.size())
        {
            throw std::invalid_argument("Неверное число ячеек таблицы");
        }
    }
    const auto border = [&]
    {
        out << '+';
        for (const auto& column : columns)
        {
            out << std::string(column.width + 2, '-') << '+';
        }
        out << '\n';
    };
    const auto print = [&](const Cells& cells)
    {
        std::vector<Cells> lines;
        std::size_t height = 1, index = 0;
        for (const auto& column : columns)
        {
            lines.push_back(wrap(index < cells.size() ? cells[index] : "", column.width));
            height = std::max(height, lines.back().size());
            ++index;
        }
        // Одна запись может занять несколько строк; соседние ячейки дополняем до общей высоты.
        for (std::size_t row = 0; row < height; ++row)
        {
            out << '|';
            index = 0;
            for (const auto& column : columns)
            {
                const auto text = row < lines[index].size() ? lines[index][row] : "";
                out << ' ' << text << std::string(column.width - display_width(text), ' ') << " |";
                ++index;
            }
            out << '\n';
        }
    };
    // Пустая строка отделяет таблицу от предыдущего блока, но не разрывает её строки.
    out << '\n';
    border();
    Cells titles;
    for (const auto& column : columns)
    {
        titles.push_back(column.title);
    }
    print(titles);
    border();
    for (const auto& row : rows)
    {
        print(row);
        border();
    }
    if (rows.empty())
    {
        print_message(out, Tone::Info, "Записей нет.");
    }
}
} // namespace warehouse::console

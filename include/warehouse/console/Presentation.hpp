#pragma once
#include <initializer_list>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

namespace warehouse::console
{
enum class Tone
{
    Info,
    Success,
    Warning,
    Error
};

struct Column
{
    std::string title;
    std::size_t width;
};

using Cells = std::vector<std::string>;
// Заголовки, сообщения и таблицы начинают отдельный блок с одной пустой строки.
// Цвет — только для настоящего терминала; NO_COLOR отключает его явно.
void print_heading(std::ostream& out, std::string_view title);
void print_message(std::ostream& out, Tone tone, std::string_view text);
std::string format_number(double value, int precision = 3, bool trim = true);
std::size_t display_width(std::string_view text);
// Длинные значения переносятся целиком, а не обрезаются; UTF-8 не разрывается.
void print_table(std::ostream& out, std::initializer_list<Column> columns, const std::vector<Cells>& rows);
} // namespace warehouse::console

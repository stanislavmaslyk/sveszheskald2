#include "warehouse/validation/InputValidator.hpp"
#include <charconv>
#include <cmath>
#include <cstdint>

namespace warehouse::validation
{
namespace
{
template <class T>
T parse_number(std::string_view text, T minimum, T maximum)
{
    using namespace exceptions;
    require(minimum <= maximum, "Неверные границы числового поля", InvalidArgument);
    require(!text.empty(), "Введите число", InvalidNumber);
    T value{};
    // from_chars не зависит от локали; проверка end ниже запрещает принять только начало строки.
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    require(error != std::errc::result_out_of_range, "Число не помещается в числовой тип", NumberOutOfRange);
    require(!text.empty() && error == std::errc{} && end == text.data() + text.size() && std::isfinite(value),
            "Введите число целиком, без пробелов, лишних символов, NaN или Inf", InvalidNumber);
    require(value >= minimum && value <= maximum, "Число вне допустимого диапазона", NumberOutOfRange);
    return value;
}

// Декодирование строгое: запрещены overlong, суррогаты и кодовые точки > U+10FFFF.
std::uint32_t next_code_point(std::string_view value, std::size_t& index)
{
    using namespace exceptions;
    const auto first = static_cast<unsigned char>(value[index++]);
    if (first < 0x80)
    {
        return first;
    }
    int count = 0;
    std::uint32_t minimum_code = 0;
    if (first >= 0xC2 && first <= 0xDF)
    {
        count = 1;
        minimum_code = 0x80;
    }
    else if (first >= 0xE0 && first <= 0xEF)
    {
        count = 2;
        minimum_code = 0x800;
    }
    else if (first >= 0xF0 && first <= 0xF4)
    {
        count = 3;
        minimum_code = 0x10000;
    }
    require(count != 0 && index + std::size_t(count) <= value.size(), "Текст должен быть корректным UTF-8",
            InvalidText);
    std::uint32_t code = first & (0x7Fu >> (count + 1));
    for (int i = 0; i < count; ++i)
    {
        const auto byte = static_cast<unsigned char>(value[index++]);
        require((byte & 0xC0) == 0x80, "Неверный UTF-8", InvalidText);
        code = (code << 6) | (byte & 0x3F);
    }
    require(code >= minimum_code && code <= 0x10FFFF && !(code >= 0xD800 && code <= 0xDFFF),
            "Неверная кодовая точка UTF-8", InvalidText);
    return code;
}

bool is_space(std::uint32_t code)
{
    return code == 32 || code == 0xA0 || code == 0x1680 || (code >= 0x2000 && code <= 0x200A) ||
           code == 0x2028 || code == 0x2029 || code == 0x202F || code == 0x205F || code == 0x3000;
}

template <class T, class Parse>
std::optional<T> read(const NextLine& next, const ReportInputError& report, T minimum, T maximum, Parse parse)
{
    exceptions::require(bool(next) && bool(report) && std::isfinite(minimum) && std::isfinite(maximum) &&
                            minimum <= maximum,
                        "Неверные параметры повторного ввода", exceptions::InvalidArgument);
    // Повторяем лишь ошибки разбора. Ошибка самого источника строки не должна превращаться в вечный повтор.
    while (const auto line = next())
    {
        try
        {
            return parse(*line, minimum, maximum);
        }
        catch (const exceptions::InputException& error)
        {
            report(error);
        }
    }
    return std::nullopt;
}
} // namespace

long long InputValidator::parse_integer(std::string_view text, long long minimum, long long maximum)
{
    return parse_number(text, minimum, maximum);
}

double InputValidator::parse_real(std::string_view text, double minimum, double maximum)
{
    exceptions::require(std::isfinite(minimum) && std::isfinite(maximum), "Границы должны быть конечными",
                        exceptions::InvalidArgument);
    return parse_number(text, minimum, maximum);
}

void InputValidator::validate_text(std::string_view value, std::size_t maximum, bool allow_empty)
{
    std::size_t index = 0, count = 0;
    bool visible = false;
    while (index < value.size())
    {
        const auto code = next_code_point(value, index);
        exceptions::require(code >= 32 && !(code >= 0x7F && code <= 0x9F), "Управляющие символы запрещены",
                            exceptions::InvalidText);
        visible = visible || !is_space(code);
        ++count;
    }
    exceptions::require(count <= maximum && (visible || (allow_empty && value.empty())),
                        "Пустой или слишком длинный текст", exceptions::InvalidText);
}

void InputValidator::validate_identifier(std::string_view value)
{
    validate_text(value, 80);
    std::size_t index = 0;
    while (index < value.size())
    {
        const auto code = next_code_point(value, index);
        exceptions::require(!is_space(code), "Артикул не должен содержать пробельные символы",
                            exceptions::InvalidText);
    }
}

void InputValidator::validate_surname(std::string_view value)
{
    validate_text(value, 80);
    bool latin = false, russian = false;
    std::size_t index = 0;
    while (index < value.size())
    {
        const auto code = next_code_point(value, index);
        const bool en = (code >= 'A' && code <= 'Z') || (code >= 'a' && code <= 'z');
        const bool ru = (code >= 0x410 && code <= 0x44F) || code == 0x401 || code == 0x451;
        exceptions::require(en || ru, "Фамилия: только английские либо русские буквы",
                            exceptions::InvalidText);
        latin = latin || en;
        russian = russian || ru;
    }
    exceptions::require(!(latin && russian), "Нельзя смешивать алфавиты в фамилии", exceptions::InvalidText);
}

std::optional<long long> InputValidator::read_integer(const NextLine& next, const ReportInputError& report,
                                                      long long minimum, long long maximum)
{
    return read(next, report, minimum, maximum, parse_integer);
}

std::optional<double> InputValidator::read_real(const NextLine& next, const ReportInputError& report,
                                                double minimum, double maximum)
{
    return read(next, report, minimum, maximum, parse_real);
}
} // namespace warehouse::validation

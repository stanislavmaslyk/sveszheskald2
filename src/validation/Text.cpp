#include "warehouse/validation/Text.hpp"
#include "warehouse/exceptions/InputException.hpp"
#include <cstdint>

namespace warehouse::validation
{
namespace
{
// Декодирование строгое: запрещены overlong, суррогаты и кодовые точки > U+10FFFF.
std::uint32_t next(std::string_view value, std::size_t& index)
{
    using namespace exceptions;
    const auto first = static_cast<unsigned char>(value[index++]);
    if (first < 0x80)
    {
        return first;
    }
    int count = first >= 0xC2 && first <= 0xDF   ? 1
                : first >= 0xE0 && first <= 0xEF ? 2
                : first >= 0xF0 && first <= 0xF4 ? 3
                                                 : 0;
    require(count != 0 && index + std::size_t(count) <= value.size(), "Текст должен быть корректным UTF-8",
            InvalidText);
    std::uint32_t code = first & (0x7Fu >> (count + 1));
    for (int i = 0; i < count; ++i)
    {
        const auto byte = static_cast<unsigned char>(value[index++]);
        require((byte & 0xC0) == 0x80, "Неверный UTF-8", InvalidText);
        code = (code << 6) | (byte & 0x3F);
    }
    require(code >= (count == 1   ? 0x80u
                     : count == 2 ? 0x800u
                                  : 0x10000u) &&
                code <= 0x10FFFF && !(code >= 0xD800 && code <= 0xDFFF),
            "Неверная кодовая точка UTF-8", InvalidText);
    return code;
}
} // namespace

void validate_text(std::string_view value, std::size_t maximum, bool allow_empty)
{
    std::size_t index = 0, count = 0;
    bool visible = false;
    while (index < value.size())
    {
        const auto code = next(value, index);
        exceptions::require(code >= 32 && !(code >= 0x7F && code <= 0x9F), "Управляющие символы запрещены",
                            exceptions::InvalidText);
        visible = visible || (code != 32 && code != 0xA0);
        ++count;
    }
    exceptions::require(count <= maximum && (visible || (allow_empty && value.empty())),
                        "Пустой или слишком длинный текст", exceptions::InvalidText);
}

void validate_identifier(std::string_view value)
{
    validate_text(value, 80);
    std::size_t index = 0;
    while (index < value.size())
    {
        const auto code = next(value, index);
        const bool space = code == 32 || code == 0xA0 || code == 0x1680 ||
                           (code >= 0x2000 && code <= 0x200A) || code == 0x2028 || code == 0x2029 ||
                           code == 0x202F || code == 0x205F || code == 0x3000;
        exceptions::require(!space, "Артикул не должен содержать пробельные символы",
                            exceptions::InvalidText);
    }
}

void validate_surname(std::string_view value)
{
    validate_text(value, 80);
    bool latin = false, russian = false;
    std::size_t index = 0;
    while (index < value.size())
    {
        const auto code = next(value, index);
        const bool en = (code >= 'A' && code <= 'Z') || (code >= 'a' && code <= 'z');
        const bool ru = (code >= 0x410 && code <= 0x44F) || code == 0x401 || code == 0x451;
        exceptions::require(en || ru, "Фамилия: только английские либо русские буквы",
                            exceptions::InvalidText);
        latin = latin || en;
        russian = russian || ru;
    }
    exceptions::require(!(latin && russian), "Нельзя смешивать алфавиты в фамилии", exceptions::InvalidText);
}
} // namespace warehouse::validation

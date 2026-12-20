#include "warehouse/validation/TextValidator.hpp"
#include "warehouse/exceptions/InputException.hpp"

namespace warehouse::validation
{
void TextValidator::checkText(std::string_view value, std::size_t maximum, bool allow_empty)
{
    std::size_t index = 0, count = 0;
    bool visible = false;
    while (index < value.size())
    {
        const auto code = readUtf8Char(value, index);
        if (code < 32 || (code >= 0x7F && code <= 0x9F))
        {
            throw exceptions::InputException(exceptions::InvalidText, "Управляющие символы запрещены");
        }
        visible = visible || !isSpace(code);
        ++count;
    }
    if (count > maximum || (!visible && !(allow_empty && value.empty())))
    {
        throw exceptions::InputException(exceptions::InvalidText, "Пустой или слишком длинный текст");
    }
}

void TextValidator::checkArticle(std::string_view value)
{
    checkText(value, 80);
    std::size_t index = 0;
    while (index < value.size())
    {
        const auto code = readUtf8Char(value, index);
        if (isSpace(code))
        {
            throw exceptions::InputException(exceptions::InvalidText,
                                             "Артикул не должен содержать пробельные символы");
        }
    }
}

void TextValidator::checkSurname(std::string_view value)
{
    checkText(value, 80);
    bool latin = false, russian = false;
    std::size_t index = 0;
    while (index < value.size())
    {
        const auto code = readUtf8Char(value, index);
        const bool en = (code >= 'A' && code <= 'Z') || (code >= 'a' && code <= 'z');
        const bool ru = (code >= 0x410 && code <= 0x44F) || code == 0x401 || code == 0x451;
        if (!en && !ru)
        {
            throw exceptions::InputException(exceptions::InvalidText,
                                             "Фамилия: только английские либо русские буквы");
        }
        latin = latin || en;
        russian = russian || ru;
    }
    if (latin && russian)
    {
        throw exceptions::InputException(exceptions::InvalidText, "Нельзя смешивать алфавиты в фамилии");
    }
}

// Проверяем длину UTF-8 последовательности и допустимость кода символа.
std::uint32_t TextValidator::readUtf8Char(std::string_view value, std::size_t& index)
{
    const auto first = static_cast<unsigned char>(value[index++]);
    if (first < 0x80)
    {
        return first;
    }
    int count = 0;
    std::uint32_t minimum_code = 0;
    std::uint32_t code = 0;
    if (first >= 0xC2 && first <= 0xDF)
    {
        code = first & 0x1F;
        count = 1;
        minimum_code = 0x80;
    }
    else if (first >= 0xE0 && first <= 0xEF)
    {
        code = first & 0x0F;
        count = 2;
        minimum_code = 0x800;
    }
    else if (first >= 0xF0 && first <= 0xF4)
    {
        code = first & 0x07;
        count = 3;
        minimum_code = 0x10000;
    }
    if (count == 0 || index + std::size_t(count) > value.size())
    {
        throw exceptions::InputException(exceptions::InvalidText, "Текст должен быть корректным UTF-8");
    }
    for (int i = 0; i < count; ++i)
    {
        const auto byte = static_cast<unsigned char>(value[index++]);
        if ((byte & 0xC0) != 0x80)
        {
            throw exceptions::InputException(exceptions::InvalidText, "Неверный UTF-8");
        }
        code = (code << 6) | (byte & 0x3F);
    }
    if (code < minimum_code || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF))
    {
        throw exceptions::InputException(exceptions::InvalidText, "Неверная кодовая точка UTF-8");
    }
    return code;
}

bool TextValidator::isSpace(std::uint32_t code)
{
    return code == 32 || code == 0xA0 || code == 0x1680 || (code >= 0x2000 && code <= 0x200A) ||
           code == 0x2028 || code == 0x2029 || code == 0x202F || code == 0x205F || code == 0x3000;
}

} // namespace warehouse::validation

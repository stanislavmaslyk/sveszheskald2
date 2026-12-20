#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace warehouse::validation
{
// Проверки готового текста. Не читает ввод и ничего не печатает.
class TextValidator
{
private:
    static std::uint32_t readUtf8Char(std::string_view value, std::size_t& index);
    static bool isSpace(std::uint32_t code);

public:
    static void checkText(std::string_view value, std::size_t maximum, bool allow_empty = false);
    static void checkArticle(std::string_view value);
    static void checkSurname(std::string_view value);
};
} // namespace warehouse::validation

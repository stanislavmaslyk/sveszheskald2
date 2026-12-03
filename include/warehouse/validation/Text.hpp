#pragma once
#include <cstddef>
#include <string_view>

namespace warehouse::validation
{
void validate_text(std::string_view value, std::size_t maximum, bool allow_empty = false);
void validate_identifier(std::string_view value);
void validate_surname(std::string_view value);
} // namespace warehouse::validation

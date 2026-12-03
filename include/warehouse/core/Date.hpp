#pragma once
#include <compare>
#include <string>
#include <string_view>

namespace warehouse::core
{
struct Date
{
    int year{}, month{}, day{};
    bool is_valid() const noexcept;
    std::string to_string() const;
    int days_to(Date other) const;
    static Date parse(std::string_view text);
    static Date current_date();
    auto operator<=>(const Date&) const = default;
};
} // namespace warehouse::core

#include "warehouse/core/Date.hpp"
#include "warehouse/exceptions/InputException.hpp"
#include "warehouse/validation/InputValidator.hpp"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace warehouse::core
{
namespace
{
std::chrono::year_month_day calendar(Date date)
{
    return std::chrono::year(date.year) / std::chrono::month(unsigned(date.month)) / unsigned(date.day);
}
} // namespace

bool Date::is_valid() const noexcept
{
    return year >= 1900 && year <= 9999 && month >= 1 && month <= 12 && day >= 1 && day <= 31 &&
           calendar(*this).ok();
}

std::string Date::to_string() const
{
    std::ostringstream out;
    out << std::setfill('0') << std::setw(2) << day << '.' << std::setw(2) << month << '.' << std::setw(4)
        << year;
    return out.str();
}

Date Date::parse(std::string_view text)
{
    using namespace exceptions;
    try
    {
        require(text.size() == 10 && text[2] == '.' && text[5] == '.', "Формат даты: ДД.ММ.ГГГГ",
                InvalidDate);
        Date result{int(validation::InputValidator::parse_integer(text.substr(6, 4), 1900, 9999)),
                    int(validation::InputValidator::parse_integer(text.substr(3, 2), 1, 12)),
                    int(validation::InputValidator::parse_integer(text.substr(0, 2), 1, 31))};
        require(result.is_valid() && result.to_string() == text, "Такой календарной даты не существует",
                InvalidDate);
        return result;
    }
    catch (const InputException& error)
    {
        throw InputException(InvalidDate, error.what(), "date");
    }
}

Date Date::current_date()
{
    const auto time = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    const bool ok = localtime_s(&local, &time) == 0;
#else
    const bool ok = localtime_r(&time, &local) != nullptr;
#endif
    exceptions::require(ok, "Не удалось определить текущую дату", exceptions::InvalidDate);
    return {local.tm_year + 1900, local.tm_mon + 1, local.tm_mday};
}

int Date::days_to(Date other) const
{
    exceptions::require(is_valid() && other.is_valid(), "Неверная дата", exceptions::InvalidDate);
    return int((std::chrono::sys_days(calendar(other)) - std::chrono::sys_days(calendar(*this))).count());
}
} // namespace warehouse::core

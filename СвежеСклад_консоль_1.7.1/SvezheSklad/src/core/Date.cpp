#include "warehouse/core/Date.hpp"
#include "warehouse/exceptions/InputException.hpp"
#include <charconv>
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
        Date result;
        const char* begin = text.data();
        const auto day = std::from_chars(begin, begin + 2, result.day);
        const auto month = std::from_chars(begin + 3, begin + 5, result.month);
        const auto year = std::from_chars(begin + 6, begin + 10, result.year);
        require(day.ec == std::errc{} && day.ptr == begin + 2 && month.ec == std::errc{} &&
                    month.ptr == begin + 5 && year.ec == std::errc{} && year.ptr == begin + 10,
                "Неверные числа в дате", InvalidDate);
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

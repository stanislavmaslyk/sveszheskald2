#include "warehouse/console/Input.hpp"
#include "warehouse/console/Presentation.hpp"
#include "warehouse/core/Inventory.hpp"
#include "warehouse/core/Product.hpp"
#include "warehouse/exceptions/FileException.hpp"
#include "warehouse/validation/InputValidator.hpp"
#include <algorithm>

namespace warehouse::console
{
Input::Input(std::istream& in, std::ostream& out) : in_(in), out_(out)
{
}

bool Input::has_ended() const noexcept
{
    return eof_;
}

std::optional<std::string> Input::read_line(const std::string& prompt)
{
    out_ << "  > " << prompt << ": " << std::flush;
    std::string value;
    // Флаг отличает EOF от :q: EOF завершает приложение, а :q отменяет только текущую команду.
    if (!std::getline(in_, value))
    {
        eof_ = true;
        return std::nullopt;
    }
    if (!value.empty() && value.back() == '\r')
    {
        value.pop_back();
    }
    if (value == ":q")
    {
        return std::nullopt;
    }
    // Экранируем литерал :q и сохраняем возможность ввести его с ведущими обратными косыми.
    const auto command = value.find_first_not_of('\\');
    if (command != std::string::npos && command > 0 && value.substr(command) == ":q")
    {
        value.erase(0, 1);
    }
    return value;
}

void Input::report_error(const std::exception& error)
{
    const auto* typed = dynamic_cast<const exceptions::AppException*>(&error);
    std::string description =
        typed && typed->get_code() == exceptions::InputCancelled ? "Отменено" : "Ошибка";
    if (typed)
    {
        description += " [код " + std::to_string(typed->get_code()) + "]";
    }
    description += ": " + std::string(error.what());
    if (const auto* file = dynamic_cast<const exceptions::FileException*>(&error);
        file && !file->get_path().empty())
    {
        description += "\n    Файл/папка: " + file->get_path();
    }
    print_message(out_, typed && typed->get_code() == exceptions::InputCancelled ? Tone::Info : Tone::Error,
                  description);
}

long long Input::read_integer(const std::string& prompt, long long minimum, long long maximum)
{
    const auto value = validation::InputValidator::read_integer(
        [&]
        {
            return read_line(prompt);
        },
        [&](const auto& e)
        {
            report_error(e);
        },
        minimum, maximum);
    if (!value)
    {
        throw exceptions::InputException(exceptions::InputCancelled, "Ввод отменён");
    }
    return *value;
}

double Input::read_number(const std::string& prompt, double minimum, double maximum)
{
    const auto value = validation::InputValidator::read_real(
        [&]
        {
            auto text = read_line(prompt);
            if (text)
            {
                std::replace(text->begin(), text->end(), ',', '.');
            }
            return text;
        },
        [&](const auto& e)
        {
            report_error(e);
        },
        minimum, maximum);
    if (!value)
    {
        throw exceptions::InputException(exceptions::InputCancelled, "Ввод отменён");
    }
    return *value;
}

double Input::read_price(const std::string& prompt)
{
    while (true)
    {
        const auto value = read_number(prompt, .01, 1e7);
        try
        {
            core::Product::validate_price(value);
            return value;
        }
        catch (const exceptions::InputException& error)
        {
            report_error(error);
        }
    }
}

std::string Input::read_text(const std::string& prompt, std::size_t maximum, const std::string& initial,
                             bool allow_empty)
{
    while (true)
    {
        const auto value = read_line(prompt + (initial.empty() ? "" : " [Enter: " + initial + "]"));
        if (!value)
        {
            throw exceptions::InputException(exceptions::InputCancelled, "Ввод отменён");
        }
        const auto result = value->empty() ? initial : *value;
        try
        {
            validation::InputValidator::validate_text(result, maximum, allow_empty);
            return result;
        }
        catch (const exceptions::InputException& e)
        {
            report_error(e);
        }
    }
}

std::string Input::read_surname(const std::string& initial)
{
    while (true)
    {
        const auto value = read_text("Фамилия ответственного (только буквы; '-' — не указывать)", 80,
                                     initial.empty() ? "-" : initial);
        if (value == "-")
        {
            return {};
        }
        try
        {
            validation::InputValidator::validate_surname(value);
            return value;
        }
        catch (const exceptions::InputException& e)
        {
            report_error(e);
        }
    }
}

core::Date Input::read_date(const std::string& prompt, core::Date initial)
{
    while (true)
    {
        const auto value = read_text(prompt + " (ДД.ММ.ГГГГ)", 10, initial.to_string());
        try
        {
            return core::Date::parse(value);
        }
        catch (const exceptions::InputException& e)
        {
            report_error(e);
        }
    }
}

double Input::read_amount(const std::string& prompt, core::UnitOfMeasure unit, bool zero, double initial)
{
    while (true)
    {
        const auto value = read_line(
            prompt + ", " + std::string(core::to_string(unit)) +
            (unit == core::UnitOfMeasure::Pieces ? " (целое" : " (до 3 дробных знаков") +
            (zero ? ", можно 0)" : ", больше 0)") + " [Enter: " + console::format_number(initial) + "]");
        if (!value)
        {
            throw exceptions::InputException(exceptions::InputCancelled, "Ввод отменён");
        }
        try
        {
            auto raw = *value;
            std::replace(raw.begin(), raw.end(), ',', '.');
            const double result = raw.empty() ? initial : validation::InputValidator::parse_real(raw, 0, 1e9);
            validate_amount(result, unit, zero);
            return result;
        }
        catch (const exceptions::InputException& e)
        {
            report_error(e);
        }
    }
}

bool Input::confirm(const std::string& message)
{
    console::print_message(out_, Tone::Warning, message);
    out_ << "    Enter — нет.\n";
    while (true)
    {
        const auto value = read_line("1 — да, 0 — нет");
        if (!value)
        {
            throw exceptions::InputException(exceptions::InputCancelled, "Ввод отменён");
        }
        try
        {
            const bool yes = !value->empty() && validation::InputValidator::parse_integer(*value, 0, 1) == 1;
            if (!yes)
            {
                console::print_message(out_, Tone::Info, "Отменено. Данные не изменены.");
            }
            return yes;
        }
        catch (const exceptions::InputException& failure)
        {
            this->report_error(failure);
        }
    }
}
} // namespace warehouse::console

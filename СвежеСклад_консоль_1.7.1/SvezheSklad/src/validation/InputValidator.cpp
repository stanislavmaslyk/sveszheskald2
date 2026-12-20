#include "warehouse/validation/InputValidator.hpp"
#include "warehouse/console/Presentation.hpp"
#include "warehouse/validation/TextValidator.hpp"
#include <cerrno>
#include <cmath>
#include <limits>
#include <sstream>

namespace warehouse::validation
{
// Числа читаем сразу через >>, текстовые поля — через getline.
InputValidator::InputValidator(std::istream& in, std::ostream& out) : in_(in), out_(out)
{
}

bool InputValidator::isEndOfInput() const noexcept
{
    return eof_;
}

std::string InputValidator::readLine(const std::string& prompt)
{
    out_ << "  > " << prompt << ": " << std::flush;
    std::string line;
    if (!std::getline(in_, line))
    {
        eof_ = true;
        throw exceptions::InputException(exceptions::InputCancelled, "Ввод завершён");
    }
    if (!line.empty() && line.back() == '\r')
    {
        line.pop_back();
    }
    if (line == ":q")
    {
        throw exceptions::InputException(exceptions::InputCancelled, "Ввод отменён");
    }
    // \:q вводит буквальное :q; дополнительная косая экранирует ведущие косые.
    const auto command = line.find_first_not_of('\\');
    if (command != std::string::npos && command > 0 && line.substr(command) == ":q")
    {
        line.erase(0, 1);
    }
    return line;
}

// Пропускаем пробелы и табуляцию, но не переходим на следующую строку.
void InputValidator::skipBlanks()
{
    while (in_.peek() == ' ' || in_.peek() == '\t')
    {
        in_.get();
    }
}

void InputValidator::discardLine()
{
    in_.clear();
    in_.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

bool InputValidator::restOfLineIsEmpty()
{
    skipBlanks();
    if (in_.peek() == '\r')
    {
        in_.get();
    }
    const int next = in_.peek();
    const bool empty = next == '\n' || next == std::char_traits<char>::eof();
    discardLine();
    return empty;
}

bool InputValidator::readNumberStart(const std::string& prompt)
{
    out_ << "  > " << prompt << ": " << std::flush;
    skipBlanks();
    const int next = in_.peek();
    if (next == std::char_traits<char>::eof())
    {
        eof_ = true;
        throw exceptions::InputException(exceptions::InputCancelled, "Ввод завершён");
    }
    if (next == '\n' || next == '\r')
    {
        if (!restOfLineIsEmpty())
        {
            throw exceptions::InputException(exceptions::InvalidNumber, "Лишние символы в строке");
        }
        return false;
    }
    if (next == ':')
    {
        in_.get();
        if (in_.peek() == 'q')
        {
            in_.get();
            if (restOfLineIsEmpty())
            {
                throw exceptions::InputException(exceptions::InputCancelled, "Ввод отменён");
            }
        }
        else
        {
            discardLine();
        }
        throw exceptions::InputException(exceptions::InvalidNumber, "Введите число либо :q для отмены");
    }
    return true;
}

void InputValidator::printError(const std::exception& error)
{
    const auto* typed = dynamic_cast<const exceptions::AppException*>(&error);
    const bool cancelled = typed && typed->get_code() == exceptions::InputCancelled;
    std::ostringstream message;
    if (typed)
    {
        typed->print(message);
    }
    else
    {
        message << "Ошибка: " << error.what();
    }
    console::print_message(out_, cancelled ? console::Tone::Info : console::Tone::Error, message.str());
}

long long InputValidator::readInt(const std::string& prompt, long long minimum, long long maximum)
{
    if (minimum > maximum)
    {
        throw exceptions::InputException(exceptions::InvalidArgument, "Неверные границы целого числа");
    }
    while (true)
    {
        try
        {
            if (!readNumberStart(prompt))
            {
                throw exceptions::InputException(exceptions::InvalidNumber, "Введите целое число");
            }
            long long value = 0;
            if (!(in_ >> std::noskipws >> value))
            {
                discardLine();
                const bool overflow = value == std::numeric_limits<long long>::min() ||
                                      value == std::numeric_limits<long long>::max();
                throw exceptions::InputException(overflow ? exceptions::NumberOutOfRange
                                                          : exceptions::InvalidNumber,
                                                 "Не удалось прочитать целое число");
            }
            if (!restOfLineIsEmpty())
            {
                throw exceptions::InputException(exceptions::InvalidNumber,
                                                 "Лишние символы после целого числа");
            }
            if (value < minimum || value > maximum)
            {
                throw exceptions::InputException(exceptions::NumberOutOfRange,
                                                 "Число вне допустимого диапазона");
            }
            return value;
        }
        catch (const exceptions::InputException& error)
        {
            if (error.get_code() == exceptions::InputCancelled)
            {
                throw;
            }
            printError(error);
        }
    }
}

double InputValidator::readDouble(const std::string& prompt, double minimum, double maximum)
{
    return readDouble(prompt, minimum, maximum, false, 0);
}

double InputValidator::readDouble(const std::string& prompt, double minimum, double maximum, double initial)
{
    return readDouble(prompt, minimum, maximum, true, initial);
}

double InputValidator::readDouble(const std::string& prompt, double minimum, double maximum, bool use_initial,
                                  double initial)
{
    if (!std::isfinite(minimum) || !std::isfinite(maximum) || minimum > maximum)
    {
        throw exceptions::InputException(exceptions::InvalidArgument, "Неверные границы дробного числа");
    }
    while (true)
    {
        try
        {
            if (!readNumberStart(prompt))
            {
                if (use_initial)
                {
                    if (!std::isfinite(initial) || initial < minimum || initial > maximum)
                    {
                        throw exceptions::InputException(exceptions::NumberOutOfRange,
                                                         "Начальное число вне диапазона");
                    }
                    return initial;
                }
                throw exceptions::InputException(exceptions::InvalidNumber, "Введите дробное число");
            }
            double value = 0;
            errno = 0;
            if (!(in_ >> std::noskipws >> value) || errno == ERANGE)
            {
                const bool range_error = errno == ERANGE;
                discardLine();
                throw exceptions::InputException(range_error ? exceptions::NumberOutOfRange
                                                             : exceptions::InvalidNumber,
                                                 "Не удалось прочитать дробное число");
            }
            if (!restOfLineIsEmpty())
            {
                throw exceptions::InputException(
                    exceptions::InvalidNumber, "Лишние символы после числа. Дробная часть отделяется точкой");
            }
            if (!std::isfinite(value) || value < minimum || value > maximum)
            {
                throw exceptions::InputException(exceptions::NumberOutOfRange,
                                                 "Число вне допустимого диапазона");
            }
            return value;
        }
        catch (const exceptions::InputException& error)
        {
            if (error.get_code() == exceptions::InputCancelled)
            {
                throw;
            }
            printError(error);
        }
    }
}

std::string InputValidator::readNonEmptyLine(const std::string& prompt, std::size_t maximum,
                                             const std::string& initial)
{
    if (maximum == 0)
    {
        throw exceptions::InputException(exceptions::InvalidArgument,
                                         "Длина непустого поля должна быть положительной");
    }
    while (true)
    {
        const auto line = readLine(prompt + (initial.empty() ? "" : " [Enter: " + initial + "]"));
        const auto result = line.empty() ? initial : line;
        try
        {
            TextValidator::checkText(result, maximum);
            return result;
        }
        catch (const exceptions::InputException& error)
        {
            printError(error);
        }
    }
}

std::string InputValidator::readOptionalLine(const std::string& prompt, std::size_t maximum)
{
    while (true)
    {
        const auto line = readLine(prompt);
        try
        {
            TextValidator::checkText(line, maximum, true);
            return line;
        }
        catch (const exceptions::InputException& error)
        {
            printError(error);
        }
    }
}

std::string InputValidator::readSurname(const std::string& initial)
{
    while (true)
    {
        const auto value = readNonEmptyLine("Фамилия ответственного (только буквы; '-' — не указывать)", 80,
                                            initial.empty() ? "-" : initial);
        if (value == "-")
        {
            return {};
        }
        try
        {
            TextValidator::checkSurname(value);
            return value;
        }
        catch (const exceptions::InputException& e)
        {
            printError(e);
        }
    }
}

core::Date InputValidator::readDate(const std::string& prompt, core::Date initial)
{
    while (true)
    {
        try
        {
            if (!readNumberStart(prompt + " (ДД.ММ.ГГГГ) [Enter: " + initial.to_string() + "]"))
            {
                if (!initial.is_valid())
                {
                    throw exceptions::InputException(exceptions::InvalidDate, "Неверная начальная дата");
                }
                return initial;
            }
            core::Date value;
            if (!(in_ >> std::noskipws >> value.day) || in_.peek() != '.')
            {
                discardLine();
                throw exceptions::InputException(exceptions::InvalidDate, "Формат даты: ДД.ММ.ГГГГ");
            }
            in_.get(); // первая точка
            // Не разрешаем operator>> пропустить перевод строки и забрать следующее поле.
            skipBlanks();
            if (in_.peek() < '0' || in_.peek() > '9' || !(in_ >> std::noskipws >> value.month) ||
                in_.peek() != '.')
            {
                discardLine();
                throw exceptions::InputException(exceptions::InvalidDate, "Формат даты: ДД.ММ.ГГГГ");
            }
            in_.get(); // вторая точка
            skipBlanks();
            if (in_.peek() < '0' || in_.peek() > '9' || !(in_ >> std::noskipws >> value.year))
            {
                discardLine();
                throw exceptions::InputException(exceptions::InvalidDate, "Формат даты: ДД.ММ.ГГГГ");
            }
            if (!restOfLineIsEmpty() || !value.is_valid())
            {
                throw exceptions::InputException(exceptions::InvalidDate,
                                                 "Неверная дата или лишние символы после неё");
            }
            return value;
        }
        catch (const exceptions::InputException& error)
        {
            if (error.get_code() == exceptions::InputCancelled)
            {
                throw;
            }
            printError(error);
        }
    }
}

bool InputValidator::confirm(const std::string& message)
{
    console::print_message(out_, console::Tone::Warning, message);
    out_ << "    Enter — нет.\n";
    while (true)
    {
        try
        {
            int value = 0;
            if (readNumberStart("1 — да, 0 — нет"))
            {
                if (!(in_ >> std::noskipws >> value))
                {
                    discardLine();
                    throw exceptions::InputException(exceptions::InvalidNumber, "Введите 1 или 0");
                }
                if (!restOfLineIsEmpty() || (value != 0 && value != 1))
                {
                    throw exceptions::InputException(exceptions::InvalidNumber,
                                                     "Введите 1 или 0 без лишних символов");
                }
            }
            if (value == 0)
            {
                console::print_message(out_, console::Tone::Info, "Отменено. Данные не изменены.");
            }
            return value == 1;
        }
        catch (const exceptions::InputException& error)
        {
            if (error.get_code() == exceptions::InputCancelled)
            {
                throw;
            }
            printError(error);
        }
    }
}

} // namespace warehouse::validation

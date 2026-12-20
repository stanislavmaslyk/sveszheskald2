#pragma once
#include "warehouse/core/Date.hpp"
#include "warehouse/exceptions/InputException.hpp"
#include <cstddef>
#include <iostream>
#include <string>

namespace warehouse::validation
{
// По умолчанию ввод идёт из cin, сообщения выводятся в cout.
// При необходимости можно передать другие потоки через конструктор.
class InputValidator
{
private:
    std::istream& in_;
    std::ostream& out_;
    bool eof_{};
    std::string readLine(const std::string& prompt);
    void skipBlanks();
    void discardLine();
    bool restOfLineIsEmpty();
    // Печатает приглашение, обрабатывает :q/EOF; false означает пустую строку.
    bool readNumberStart(const std::string& prompt);
    double readDouble(const std::string& prompt, double minimum, double maximum, bool use_initial,
                      double initial);

public:
    explicit InputValidator(std::istream& in = std::cin, std::ostream& out = std::cout);
    bool isEndOfInput() const noexcept;
    void printError(const std::exception& error);
    long long readInt(const std::string& prompt, long long minimum, long long maximum);
    double readDouble(const std::string& prompt, double minimum, double maximum);
    double readDouble(const std::string& prompt, double minimum, double maximum, double initial);
    std::string readNonEmptyLine(const std::string& prompt, std::size_t maximum = 200,
                                 const std::string& initial = {});
    std::string readOptionalLine(const std::string& prompt, std::size_t maximum = 200);
    std::string readSurname(const std::string& initial = {});
    core::Date readDate(const std::string& prompt, core::Date initial);
    bool confirm(const std::string& message);
};
} // namespace warehouse::validation

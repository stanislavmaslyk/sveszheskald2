#pragma once
#include "warehouse/core/Date.hpp"
#include "warehouse/core/GroceryTypes.hpp"
#include <istream>
#include <optional>
#include <ostream>

namespace warehouse::console
{
class Input
{
private:
    std::istream& in_;
    std::ostream& out_;
    bool eof_{};
    std::optional<std::string> read_line(const std::string& prompt);

public:
    Input(std::istream& in, std::ostream& out);
    bool has_ended() const noexcept;
    void report_error(const std::exception& error);
    long long read_integer(const std::string& prompt, long long minimum, long long maximum);
    double read_number(const std::string& prompt, double minimum, double maximum);
    double read_price(const std::string& prompt);
    double read_amount(const std::string& prompt, core::UnitOfMeasure unit, bool zero, double initial);
    std::string read_text(const std::string& prompt, std::size_t maximum, const std::string& initial = {},
                          bool allow_empty = false);
    std::string read_surname(const std::string& initial = {});
    core::Date read_date(const std::string& prompt, core::Date initial);
    bool confirm(const std::string& message);
};
} // namespace warehouse::console

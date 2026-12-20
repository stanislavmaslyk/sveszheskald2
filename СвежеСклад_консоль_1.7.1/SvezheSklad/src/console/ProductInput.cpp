#include "warehouse/console/ProductInput.hpp"
#include "warehouse/console/Presentation.hpp"
#include "warehouse/core/Inventory.hpp"
#include "warehouse/core/Product.hpp"
#include "warehouse/validation/TextValidator.hpp"

namespace warehouse::console
{
std::string readArticle(validation::InputValidator& input, const std::string& prompt)
{
    while (true)
    {
        const auto line = input.readNonEmptyLine(prompt, 80);
        try
        {
            validation::TextValidator::checkArticle(line);
            return line;
        }
        catch (const exceptions::InputException& error)
        {
            input.printError(error);
        }
    }
}

double readPrice(validation::InputValidator& input, const std::string& prompt)
{
    while (true)
    {
        const auto value = input.readDouble(prompt, .01, 1e7);
        try
        {
            core::Product::validate_price(value);
            return value;
        }
        catch (const exceptions::InputException& error)
        {
            input.printError(error);
        }
    }
}

double readAmount(validation::InputValidator& input, const std::string& prompt, core::UnitOfMeasure unit,
                  bool zero, double initial)
{
    exceptions::require(core::unit_from_id(int(unit)).has_value(), "Неизвестная единица количества",
                        exceptions::InvalidArgument);
    while (true)
    {
        const auto value = input.readDouble(
            prompt + ", " + std::string(core::to_string(unit)) +
                (unit == core::UnitOfMeasure::Pieces ? " (целое" : " (до 3 дробных знаков") +
                (zero ? ", можно 0)" : ", больше 0)") + " [Enter: " + format_number(initial) + "]",
            0, 1e9, initial);
        try
        {
            validate_amount(value, unit, zero);
            return value;
        }
        catch (const exceptions::InputException& error)
        {
            input.printError(error);
        }
    }
}
} // namespace warehouse::console

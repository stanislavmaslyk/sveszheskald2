#pragma once
#include <ostream>
#include <string_view>

namespace warehouse::console
{
// Печать меню не читает ввод, не меняет базу и не выполняет команды.
void printMainMenu(std::ostream& out);
void printSessionMenu(std::ostream& out);
std::string_view getCommandName(int command);
} // namespace warehouse::console

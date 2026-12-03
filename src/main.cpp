#include "warehouse/console/ConsoleApp.hpp"
#include "warehouse/storage/FileStore.hpp"
#include "warehouse/storage/StorageNames.hpp"
#include "warehouse/storage/TextFile.hpp"
#include <iostream>
#include <locale>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#ifdef _WIN32
int wmain(int argc, wchar_t* argv[])
#else
int main(int argc, char* argv[])
#endif
{
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::locale::global(std::locale::classic());
    try
    {
        if (argc > 2)
        {
            std::cerr << "Использование: SvezheSklad [папка_консольной_базы]\n";
            return 2;
        }
        auto path = argc == 2 ? std::filesystem::path(argv[1])
                              : std::filesystem::path(warehouse::storage::names::database_directory);
        if (argc == 1 && std::filesystem::exists("data-console"))
        {
            if (std::filesystem::exists(path))
            {
                std::cerr << "Найдены две папки базы. Укажите нужную первым аргументом запуска.\n";
                return 2;
            }
            path = "data-console";
            warehouse::console::print_message(
                std::cout, warehouse::console::Tone::Info,
                "Обнаружена прежняя папка data-console. Используется она; новая пустая база не создаётся.");
        }
        auto store = std::make_shared<warehouse::storage::FileStore>(path);
        warehouse::service::InventoryService service(store);
        warehouse::console::print_message(std::cout, warehouse::console::Tone::Info,
                                          "База: " +
                                              warehouse::storage::path_text(std::filesystem::absolute(path)));
        warehouse::console::ConsoleApp app(service, std::cin, std::cout);
        app.run();
        return 0;
    }
    catch (const std::exception& error)
    {
        warehouse::console::Input input(std::cin, std::cerr);
        input.report_error(error);
        return 1;
    }
}

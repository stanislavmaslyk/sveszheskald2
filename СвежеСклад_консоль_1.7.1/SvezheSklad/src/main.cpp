#include "warehouse/console/ConsoleApp.hpp"
#include "warehouse/storage/FileStore.hpp"
#include "warehouse/storage/StorageNames.hpp"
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
        auto format = warehouse::storage::StorageFormat::Automatic;
        std::filesystem::path path(warehouse::storage::names::database_directory);
        bool explicit_path = false;
        bool explicit_format = false;
        for (int i = 1; i < argc; ++i)
        {
            const std::filesystem::path argument(argv[i]);
            if (argument == "--text" || argument == "--binary")
            {
                if (explicit_format)
                {
                    std::cerr << "Укажите только один формат: --text или --binary.\n";
                    return 2;
                }
                format = argument == "--binary" ? warehouse::storage::StorageFormat::Binary
                                                : warehouse::storage::StorageFormat::Text;
                explicit_format = true;
            }
            else if (warehouse::storage::File::path_text(argument).starts_with("--"))
            {
                std::cerr << "Неизвестный параметр. Используйте --text или --binary.\n";
                return 2;
            }
            else if (!explicit_path)
            {
                path = argument;
                explicit_path = true;
            }
            else
            {
                std::cerr << "Использование: SvezheSklad [папка_базы] [--text|--binary]\n";
                return 2;
            }
        }
        if (!explicit_path && std::filesystem::exists("data-console"))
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
        auto store = std::make_shared<warehouse::storage::FileStore>(path, format);
        warehouse::service::InventoryService service(store);
        warehouse::console::print_message(
            std::cout, warehouse::console::Tone::Info,
            "База: " + warehouse::storage::File::path_text(std::filesystem::absolute(path)));
        warehouse::console::ConsoleApp app(service, std::cin, std::cout);
        app.run();
        return 0;
    }
    catch (const std::exception& error)
    {
        warehouse::validation::InputValidator input(std::cin, std::cerr);
        input.printError(error);
        return 1;
    }
}

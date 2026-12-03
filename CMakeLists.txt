cmake_minimum_required(VERSION 3.21)
project(SvezheSkladConsole VERSION 1.3.3 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/W4 /utf-8 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Wshadow)
endif()
add_library(sklad_support STATIC
    src/exceptions/AppException.cpp src/exceptions/InputException.cpp
    src/exceptions/FileException.cpp src/exceptions/ContainerException.cpp
    src/validation/NumberParser.cpp src/validation/NumberInput.cpp)
target_include_directories(sklad_support PUBLIC include)
add_library(sklad_containers INTERFACE)
target_link_libraries(sklad_containers INTERFACE sklad_support)
option(SVEZHESKLAD_BUILD_APP "Build the console application" ON)
if(NOT SVEZHESKLAD_BUILD_APP)
    return()
endif()
add_library(sklad_core STATIC
    src/validation/Text.cpp src/core/Date.cpp src/core/Money.cpp
    src/core/Inventory.cpp src/core/GroceryProduct.cpp src/core/ProductFactory.cpp
    src/core/TemperatureControlledProduct.cpp src/core/ChilledProduct.cpp
    src/core/FrozenProduct.cpp src/core/DryShelfProduct.cpp src/core/ExciseAlcoholProduct.cpp
    src/storage/TextFile.cpp src/storage/StateCodec.cpp src/storage/FileStore.cpp
    src/service/InventoryService.cpp src/service/StockOperations.cpp src/service/Planning.cpp)
target_link_libraries(sklad_core PUBLIC sklad_support)
add_library(sklad_console STATIC
    src/console/Presentation.cpp src/console/Selection.cpp src/console/Input.cpp src/console/ConsoleApp.cpp
    src/console/ProductCommands.cpp src/console/StockCommands.cpp
    src/console/OrderCommands.cpp src/console/PlanningCommands.cpp)
target_link_libraries(sklad_console PUBLIC sklad_core)
add_executable(SvezheSklad src/main.cpp)
target_link_libraries(SvezheSklad PRIVATE sklad_console)

if(MINGW)
    target_link_options(SvezheSklad PRIVATE -municode)
endif()

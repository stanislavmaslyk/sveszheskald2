cmake_minimum_required(VERSION 3.21)
project(SvezheSkladConsole VERSION 1.7.1 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/W4 /utf-8 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Wshadow)
endif()
# Общие компоненты подключаются без меню, сервиса, хранилища и модели товаров.
add_library(sklad_exceptions STATIC
    src/exceptions/ErrorCode.cpp src/exceptions/AppException.cpp src/exceptions/InputException.cpp
    src/exceptions/FileException.cpp src/exceptions/ContainerException.cpp)
target_include_directories(sklad_exceptions PUBLIC include)
target_compile_features(sklad_exceptions PUBLIC cxx_std_17)
add_library(sklad_support STATIC
    src/validation/InputValidator.cpp src/validation/TextValidator.cpp
    src/core/Date.cpp src/console/Presentation.cpp)
target_link_libraries(sklad_support PUBLIC sklad_exceptions)
target_compile_features(sklad_support PUBLIC cxx_std_20)
add_library(sklad_containers INTERFACE)
target_link_libraries(sklad_containers INTERFACE sklad_exceptions)
target_compile_features(sklad_containers INTERFACE cxx_std_20)
option(SVEZHESKLAD_BUILD_APP "Build the console application" ON)
if(NOT SVEZHESKLAD_BUILD_APP)
    return()
endif()
add_library(sklad_core STATIC
    src/core/Money.cpp
    src/core/Inventory.cpp src/core/Product.cpp src/core/GroceryProduct.cpp src/core/ProductFactory.cpp
    src/core/TemperatureControlledProduct.cpp src/core/ChilledProduct.cpp
    src/core/FrozenProduct.cpp src/core/DryShelfProduct.cpp src/core/ExciseAlcoholProduct.cpp
    src/storage/File.cpp src/storage/TextFile.cpp src/storage/BinaryFile.cpp
    src/storage/StorageNames.cpp src/storage/StateCodec.cpp src/storage/FileStore.cpp
    src/service/InventoryService.cpp src/service/StockOperations.cpp src/service/Planning.cpp)
target_link_libraries(sklad_core PUBLIC sklad_support sklad_containers)
add_library(sklad_console STATIC
    src/console/ProductInput.cpp src/console/Menu.cpp src/console/Selection.cpp src/console/ConsoleApp.cpp
    src/console/ProductCommands.cpp src/console/StockCommands.cpp
    src/console/OrderCommands.cpp src/console/PlanningCommands.cpp)
target_link_libraries(sklad_console PUBLIC sklad_core)
add_executable(SvezheSklad src/main.cpp)
target_link_libraries(SvezheSklad PRIVATE sklad_console)

if(MINGW)
    target_link_options(SvezheSklad PRIVATE -municode)
endif()

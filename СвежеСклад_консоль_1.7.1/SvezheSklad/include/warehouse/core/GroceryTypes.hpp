#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace warehouse::core
{

enum class GroceryCategory : std::uint8_t
{
    DairyAndEggs = 1,
    MeatAndDeli = 2,
    FishAndSeafood = 3,
    FruitsAndVegetables = 4,
    Bakery = 5,
    ReadyMeals = 6,
    FrozenFood = 7,
    DryGrocery = 8,
    Confectionery = 9,
    NonAlcoholicBeverages = 10,
    BabyAndDietFood = 11,
    AlcoholicBeverages = 12
};

enum class UnitOfMeasure : std::uint8_t
{
    Pieces = 1,
    Kilograms = 2,
    Liters = 3
};

enum class ShelfLifeStatus : std::uint8_t
{
    Fresh = 1,
    CriticalFEFO = 2,
    Expired = 3
};

enum class StorageZone : std::uint8_t
{
    Chilled = 1,
    Frozen = 2,
    DryShelf = 3,
    ExciseAlcohol = 4
};

enum class StorageTypeTag : std::uint8_t
{
    Chilled = 1,
    Frozen = 2,
    DryShelf = 3,
    ExciseAlcohol = 4
};

// Значения перечислений сохраняются в файлах; порядок не меняется.
template <class Enum, std::size_t N>
constexpr std::string_view enum_name(Enum value, const std::string_view (&names)[N],
                                     std::string_view unknown);

[[nodiscard]] constexpr std::string_view to_string(GroceryCategory category) noexcept;

[[nodiscard]] constexpr std::string_view to_string(UnitOfMeasure unit) noexcept;

[[nodiscard]] constexpr std::string_view to_string(StorageZone zone) noexcept;

[[nodiscard]] constexpr std::string_view to_string(StorageTypeTag tag) noexcept;

[[nodiscard]] constexpr std::optional<GroceryCategory> category_from_id(int id) noexcept;

[[nodiscard]] constexpr std::optional<UnitOfMeasure> unit_from_id(int id) noexcept;
} // namespace warehouse::core

#include "warehouse/core/GroceryTypes.tpp"

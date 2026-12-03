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

// Значения перечислений записываются в файлы, поэтому начинаются с 1 и не переупорядочиваются.
template <class Enum, std::size_t N>
constexpr std::string_view enum_name(Enum value, const std::string_view (&names)[N], std::string_view unknown)
{
    const auto index = static_cast<std::size_t>(value);
    return index >= 1 && index <= N ? names[index - 1] : unknown;
}

[[nodiscard]] constexpr std::string_view to_string(GroceryCategory category) noexcept
{
    constexpr std::string_view names[] = {"Молочная продукция и яйца",
                                          "Мясо, птица и колбасные изделия",
                                          "Рыба и морепродукты",
                                          "Овощи, фрукты, зелень и грибы",
                                          "Хлебобулочные изделия",
                                          "Кулинария и готовая еда",
                                          "Замороженные продукты и мороженое",
                                          "Бакалея, крупы, масла и консервы",
                                          "Кондитерские изделия и снеки",
                                          "Безалкогольные напитки, чай и кофе",
                                          "Детское и диетическое питание",
                                          "Алкогольные и слабоалкогольные напитки"};
    return enum_name(category, names, "Неизвестная категория");
}

[[nodiscard]] constexpr std::string_view to_string(UnitOfMeasure unit) noexcept
{
    constexpr std::string_view names[] = {"шт", "кг", "л"};
    return enum_name(unit, names, "ед.");
}

[[nodiscard]] constexpr std::string_view to_string(StorageZone zone) noexcept
{
    constexpr std::string_view names[] = {"Охлаждаемая зона", "Морозильная камера (-18°C)", "Сухой склад",
                                          "Спецзона (Алкоголь УКЗ)"};
    return enum_name(zone, names, "Неизвестная зона");
}

[[nodiscard]] constexpr std::string_view to_string(StorageTypeTag tag) noexcept
{
    constexpr std::string_view names[] = {"Охлаждаемый", "Заморозка", "Сухой склад", "Алкоголь (УКЗ)"};
    return enum_name(tag, names, "Неизвестный тип хранения");
}

[[nodiscard]] constexpr std::optional<GroceryCategory> category_from_id(int id) noexcept
{
    if (id < 1 || id > 12)
    {
        return std::nullopt;
    }
    return static_cast<GroceryCategory>(id);
}

[[nodiscard]] constexpr std::optional<UnitOfMeasure> unit_from_id(int id) noexcept
{
    if (id < 1 || id > 3)
    {
        return std::nullopt;
    }
    return static_cast<UnitOfMeasure>(id);
}

} // namespace warehouse::core

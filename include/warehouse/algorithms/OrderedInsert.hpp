#pragma once
#include <utility>

namespace warehouse::algorithms
{
// Собственный устойчивый алгоритм: равные элементы сохраняют исходный порядок.
// Контейнер не обязан предоставлять случайный доступ или зависеть от предметной модели.
template <class Container, class T, class Compare>
void ordered_insert(Container& output, T&& value, Compare less)
{
    auto position = output.cbegin();
    while (position != output.cend() && !less(value, *position))
    {
        ++position;
    }
    output.insert(position, std::forward<T>(value));
}
} // namespace warehouse::algorithms

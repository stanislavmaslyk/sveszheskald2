#pragma once
#include <utility>

namespace warehouse::algorithms
{
// Собственный устойчивый алгоритм: равные элементы сохраняют исходный порядок.
// Контейнер не обязан предоставлять случайный доступ или зависеть от предметной модели.
template <class Container, class T, class Compare>
void ordered_insert(Container& output, T&& value, Compare less);
} // namespace warehouse::algorithms

#include "warehouse/algorithms/OrderedInsert.tpp"

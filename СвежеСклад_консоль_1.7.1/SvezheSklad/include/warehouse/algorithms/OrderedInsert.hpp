#pragma once
#include <utility>

namespace warehouse::algorithms
{
// Вставляет элемент по порядку, не меняя взаимный порядок равных элементов.
// Для обхода достаточно двунаправленных итераторов.
template <class Container, class T, class Compare>
void ordered_insert(Container& output, T&& value, Compare less);
} // namespace warehouse::algorithms

#include "warehouse/algorithms/OrderedInsert.tpp"

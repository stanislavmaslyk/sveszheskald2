#pragma once

namespace warehouse::algorithms
{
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

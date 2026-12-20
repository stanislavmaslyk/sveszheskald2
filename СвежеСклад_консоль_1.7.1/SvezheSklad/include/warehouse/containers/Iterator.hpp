#pragma once
#include "warehouse/exceptions/ContainerException.hpp"
#include <cstddef>
#include <iterator>
#include <memory>
#include <type_traits>

namespace warehouse::containers
{
template <class T>
class Deque;

// Итератор позволяет двигаться по очереди в обе стороны.
// Константный итератор позволяет читать элементы, но не изменять их.
template <class T, bool Const = false>
class Iterator
{
private:
    using Node = typename Deque<T>::Node;
    using Pointer = std::conditional_t<Const, const Node*, Node*>;
    Pointer node_{};
    const Deque<T>* owner_{};
    friend class Deque<T>;
    template <class, bool>
    friend class Iterator;

    Iterator(Pointer node, const Deque<T>* owner);
    void require_node(const char* operation) const;

public:
    using iterator_category = std::bidirectional_iterator_tag;
    using iterator_concept = std::bidirectional_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using reference = std::conditional_t<Const, const T&, T&>;
    using pointer = std::conditional_t<Const, const T*, T*>;

    Iterator() = default;
    template <bool Other>
        requires(Const && !Other)
    Iterator(const Iterator<T, Other>& other);

    reference operator*() const;
    pointer operator->() const;
    Iterator& operator++();
    Iterator operator++(int);
    Iterator& operator--();
    Iterator operator--(int);
    template <bool Other>
    bool operator==(const Iterator<T, Other>& other) const noexcept;
};
} // namespace warehouse::containers

#include "warehouse/containers/Iterator.tpp"

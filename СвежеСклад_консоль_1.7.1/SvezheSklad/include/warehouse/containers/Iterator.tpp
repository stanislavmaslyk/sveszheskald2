#pragma once

namespace warehouse::containers
{
template <class T, bool Const>
Iterator<T, Const>::Iterator(Pointer node, const Deque<T>* owner) : node_(node), owner_(owner)
{
}

template <class T, bool Const>
template <bool Other>
    requires(Const && !Other)
Iterator<T, Const>::Iterator(const Iterator<T, Other>& other) : node_(other.node_), owner_(other.owner_)
{
}

template <class T, bool Const>
void Iterator<T, Const>::require_node(const char* operation) const
{
    if (!node_)
    {
        throw exceptions::ContainerException(exceptions::ContainerIterator,
                                             "Итератор не указывает на элемент", operation,
                                             owner_ ? owner_->size() : 0);
    }
}

template <class T, bool Const>
typename Iterator<T, Const>::reference Iterator<T, Const>::operator*() const
{
    require_node("dereference");
    return node_->value;
}

template <class T, bool Const>
typename Iterator<T, Const>::pointer Iterator<T, Const>::operator->() const
{
    return std::addressof(operator*());
}

template <class T, bool Const>
Iterator<T, Const>& Iterator<T, Const>::operator++()
{
    require_node("increment");
    node_ = node_->next;
    return *this;
}

template <class T, bool Const>
Iterator<T, Const> Iterator<T, Const>::operator++(int)
{
    auto old = *this;
    ++*this;
    return old;
}

template <class T, bool Const>
Iterator<T, Const>& Iterator<T, Const>::operator--()
{
    // У end() нет узла, поэтому для --end() хвост берётся у очереди-владельца.
    auto* previous = node_ ? node_->previous : nullptr;
    if (!node_ && owner_)
    {
        previous = owner_->tail_;
    }
    if (!previous)
    {
        throw exceptions::ContainerException(exceptions::ContainerIterator,
                                             "Нельзя перейти перед началом очереди", "decrement",
                                             owner_ ? owner_->size() : 0);
    }
    node_ = previous;
    return *this;
}

template <class T, bool Const>
Iterator<T, Const> Iterator<T, Const>::operator--(int)
{
    auto old = *this;
    --*this;
    return old;
}

template <class T, bool Const>
template <bool Other>
bool Iterator<T, Const>::operator==(const Iterator<T, Other>& other) const noexcept
{
    return node_ == other.node_ && owner_ == other.owner_;
}

} // namespace warehouse::containers

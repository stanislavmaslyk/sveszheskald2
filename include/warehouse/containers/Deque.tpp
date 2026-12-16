#pragma once

// Подключается из Deque.hpp: определения доступны для любого подходящего T.
namespace warehouse::containers
{
template <class T>
template <class... Args>
Deque<T>::Node::Node(Args&&... args) : value(std::forward<Args>(args)...)
{
}

template <class T>
void Deque<T>::fail(int code, const char* operation) const
{
    throw exceptions::ContainerException(code, "Недопустимая операция двусторонней очереди", operation,
                                         size_);
}

template <class T>
template <bool Const>
Deque<T>::Iterator<Const>::Iterator(Pointer node, const Deque* owner) : node_(node), owner_(owner)
{
}

template <class T>
template <bool Const>
template <bool Other>
    requires(Const && !Other)
Deque<T>::Iterator<Const>::Iterator(const Iterator<Other>& other) : node_(other.node_), owner_(other.owner_)
{
}

template <class T>
template <bool Const>
void Deque<T>::Iterator<Const>::require_node(const char* operation) const
{
    if (!node_)
    {
        throw exceptions::ContainerException(exceptions::ContainerIterator,
                                             "Итератор не указывает на элемент", operation,
                                             owner_ ? owner_->size() : 0);
    }
}

template <class T>
template <bool Const>
typename Deque<T>::template Iterator<Const>::reference Deque<T>::Iterator<Const>::operator*() const
{
    require_node("dereference");
    return node_->value;
}

template <class T>
template <bool Const>
typename Deque<T>::template Iterator<Const>::pointer Deque<T>::Iterator<Const>::operator->() const
{
    return std::addressof(operator*());
}

template <class T>
template <bool Const>
typename Deque<T>::template Iterator<Const>& Deque<T>::Iterator<Const>::operator++()
{
    require_node("increment");
    node_ = node_->next.get();
    return *this;
}

template <class T>
template <bool Const>
typename Deque<T>::template Iterator<Const> Deque<T>::Iterator<Const>::operator++(int)
{
    auto old = *this;
    ++*this;
    return old;
}

template <class T>
template <bool Const>
typename Deque<T>::template Iterator<Const>& Deque<T>::Iterator<Const>::operator--()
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

template <class T>
template <bool Const>
typename Deque<T>::template Iterator<Const> Deque<T>::Iterator<Const>::operator--(int)
{
    auto old = *this;
    --*this;
    return old;
}

template <class T>
template <bool Const>
template <bool Other>
bool Deque<T>::Iterator<Const>::operator==(const Iterator<Other>& other) const noexcept
{
    return node_ == other.node_ && owner_ == other.owner_;
}

template <class T>
Deque<T>::Deque(const Deque& other)
    requires std::is_copy_constructible_v<T>
{
    try
    {
        for (const auto& value : other)
        {
            push_back(value);
        }
    }
    catch (...)
    {
        clear();
        throw;
    }
}

template <class T>
Deque<T>::Deque(Deque&& other) noexcept
{
    swap(other);
}

// Копия параметра создаётся до noexcept-тела; при ошибке копирования очередь не меняется.
template <class T>
Deque<T>& Deque<T>::operator=(Deque other) noexcept
{
    swap(other);
    return *this;
}

template <class T>
Deque<T>::~Deque()
{
    clear();
}

template <class T>
void Deque<T>::swap(Deque& other) noexcept
{
    head_.swap(other.head_);
    std::swap(tail_, other.tail_);
    std::swap(size_, other.size_);
}

// Сначала создаём узел: ошибка конструктора T не меняет связи и размер.
template <class T>
template <class... Args>
typename Deque<T>::iterator Deque<T>::emplace(const_iterator position, Args&&... args)
{
    if (position.owner_ != this)
    {
        fail(exceptions::ContainerIterator, "emplace: foreign iterator");
    }
    Node* next = const_cast<Node*>(position.node_);
    Node* previous = next ? next->previous : tail_;
    auto& link = previous ? previous->next : head_;
    auto node = std::make_unique<Node>(std::forward<Args>(args)...);
    auto* raw = node.get();
    node->previous = previous;
    node->next = std::move(link);
    if (next)
    {
        next->previous = raw;
    }
    else
    {
        tail_ = raw;
    }
    link = std::move(node);
    ++size_;
    return {raw, this};
}

template <class T>
template <class U>
typename Deque<T>::iterator Deque<T>::insert(const_iterator position, U&& value)
{
    return emplace(position, std::forward<U>(value));
}

template <class T>
template <class... Args>
T& Deque<T>::emplace_back(Args&&... args)
{
    return *emplace(cend(), std::forward<Args>(args)...);
}

template <class T>
template <class... Args>
T& Deque<T>::emplace_front(Args&&... args)
{
    return *emplace(cbegin(), std::forward<Args>(args)...);
}

template <class T>
template <class U>
void Deque<T>::push_back(U&& value)
{
    emplace_back(std::forward<U>(value));
}

template <class T>
template <class U>
void Deque<T>::push_front(U&& value)
{
    emplace_front(std::forward<U>(value));
}

template <class T>
typename Deque<T>::iterator Deque<T>::erase(const_iterator position)
{
    if (position.owner_ != this || !position.node_)
    {
        fail(exceptions::ContainerIterator, "erase");
    }
    auto* node = const_cast<Node*>(position.node_);
    auto* previous = node->previous;
    auto& link = previous ? previous->next : head_;
    auto old = std::move(link);
    // Перед удалением узла забираем его next, иначе unique_ptr уничтожил бы весь оставшийся хвост.
    link = std::move(old->next);
    if (link)
    {
        link->previous = previous;
    }
    else
    {
        tail_ = previous;
    }
    --size_;
    return {link.get(), this};
}

template <class T>
void Deque<T>::pop_front()
{
    if (empty())
    {
        fail(exceptions::ContainerEmpty, "pop_front");
    }
    erase(cbegin());
}

template <class T>
void Deque<T>::pop_back()
{
    if (empty())
    {
        fail(exceptions::ContainerEmpty, "pop_back");
    }
    erase({tail_, this});
}

template <class T>
T& Deque<T>::front()
{
    return const_cast<T&>(std::as_const(*this).front());
}

template <class T>
const T& Deque<T>::front() const
{
    if (empty())
    {
        fail(exceptions::ContainerEmpty, "front");
    }
    return head_->value;
}

template <class T>
T& Deque<T>::back()
{
    return const_cast<T&>(std::as_const(*this).back());
}

template <class T>
const T& Deque<T>::back() const
{
    if (empty())
    {
        fail(exceptions::ContainerEmpty, "back");
    }
    return tail_->value;
}

template <class T>
T& Deque<T>::at(size_type index)
{
    return const_cast<T&>(std::as_const(*this).at(index));
}

template <class T>
const T& Deque<T>::at(size_type index) const
{
    if (index >= size_)
    {
        fail(exceptions::ContainerIndex, "at");
    }
    // Индексный доступ O(n), начинаем с ближайшего конца.
    return index < size_ / 2 ? *std::next(cbegin(), static_cast<difference_type>(index))
                             : *std::next(crbegin(), static_cast<difference_type>(size_ - 1 - index));
}

template <class T>
bool Deque<T>::empty() const noexcept
{
    return size_ == 0;
}

template <class T>
typename Deque<T>::size_type Deque<T>::size() const noexcept
{
    return size_;
}

// Отсоединяем next до удаления: длинная цепочка разрушается без рекурсии.
template <class T>
void Deque<T>::clear() noexcept
{
    while (head_)
    {
        auto node = std::move(head_);
        head_ = std::move(node->next);
    }
    tail_ = nullptr;
    size_ = 0;
}

template <class T>
typename Deque<T>::iterator Deque<T>::begin() noexcept
{
    return {head_.get(), this};
}

template <class T>
typename Deque<T>::iterator Deque<T>::end() noexcept
{
    return {nullptr, this};
}

template <class T>
typename Deque<T>::const_iterator Deque<T>::begin() const noexcept
{
    return {head_.get(), this};
}

template <class T>
typename Deque<T>::const_iterator Deque<T>::end() const noexcept
{
    return {nullptr, this};
}

template <class T>
typename Deque<T>::const_iterator Deque<T>::cbegin() const noexcept
{
    return begin();
}

template <class T>
typename Deque<T>::const_iterator Deque<T>::cend() const noexcept
{
    return end();
}

template <class T>
typename Deque<T>::reverse_iterator Deque<T>::rbegin() noexcept
{
    return reverse_iterator(end());
}

template <class T>
typename Deque<T>::reverse_iterator Deque<T>::rend() noexcept
{
    return reverse_iterator(begin());
}

template <class T>
typename Deque<T>::const_reverse_iterator Deque<T>::rbegin() const noexcept
{
    return const_reverse_iterator(end());
}

template <class T>
typename Deque<T>::const_reverse_iterator Deque<T>::rend() const noexcept
{
    return const_reverse_iterator(begin());
}

template <class T>
typename Deque<T>::const_reverse_iterator Deque<T>::crbegin() const noexcept
{
    return rbegin();
}

template <class T>
typename Deque<T>::const_reverse_iterator Deque<T>::crend() const noexcept
{
    return rend();
}

template <class T>
void swap(Deque<T>& first, Deque<T>& second) noexcept
{
    first.swap(second);
}
} // namespace warehouse::containers

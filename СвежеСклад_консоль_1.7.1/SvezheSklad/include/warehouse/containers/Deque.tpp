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
Deque<T>::Deque(const Deque& other)
    requires std::is_copy_constructible_v<T>
{
    try
    {
        const Node* current = other.head_;
        while (current)
        {
            push_back(current->value);
            current = current->next;
        }
    }
    catch (...)
    {
        clear();
        throw;
    }
}

template <class T>
Deque<T>::Deque(Deque&& other) noexcept : head_(other.head_), tail_(other.tail_), size_(other.size_)
{
    other.head_ = nullptr;
    other.tail_ = nullptr;
    other.size_ = 0;
}

// Сначала копируем во временную очередь: ошибка не уничтожит прежнее содержимое.
template <class T>
Deque<T>& Deque<T>::operator=(const Deque& other)
    requires std::is_copy_constructible_v<T>
{
    if (this != &other)
    {
        Deque copy(other);
        swap(copy);
    }
    return *this;
}

template <class T>
Deque<T>& Deque<T>::operator=(Deque&& other) noexcept
{
    if (this != &other)
    {
        clear();
        head_ = other.head_;
        tail_ = other.tail_;
        size_ = other.size_;
        other.head_ = nullptr;
        other.tail_ = nullptr;
        other.size_ = 0;
    }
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
    std::swap(head_, other.head_);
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
    Node* node = new Node(std::forward<Args>(args)...);
    node->previous = previous;
    node->next = next;
    if (previous)
    {
        previous->next = node;
    }
    else
    {
        head_ = node;
    }
    if (next)
    {
        next->previous = node;
    }
    else
    {
        tail_ = node;
    }
    ++size_;
    return {node, this};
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
void Deque<T>::push_back(const T& value)
{
    emplace_back(value);
}

template <class T>
void Deque<T>::push_back(T&& value)
{
    emplace_back(std::move(value));
}

template <class T>
void Deque<T>::push_front(const T& value)
{
    emplace_front(value);
}

template <class T>
void Deque<T>::push_front(T&& value)
{
    emplace_front(std::move(value));
}

template <class T>
typename Deque<T>::iterator Deque<T>::erase(const_iterator position)
{
    if (position.owner_ != this || !position.node_)
    {
        fail(exceptions::ContainerIterator, "erase");
    }
    Node* node = const_cast<Node*>(position.node_);
    Node* previous = node->previous;
    Node* next = node->next;
    if (previous)
    {
        previous->next = next;
    }
    else
    {
        head_ = next;
    }
    if (next)
    {
        next->previous = previous;
    }
    else
    {
        tail_ = previous;
    }
    delete node;
    --size_;
    return {next, this};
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
    if (empty())
    {
        fail(exceptions::ContainerEmpty, "front");
    }
    return head_->value;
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
    if (empty())
    {
        fail(exceptions::ContainerEmpty, "back");
    }
    return tail_->value;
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
    // Ищем узел от ближайшего конца очереди.
    const Node* current;
    if (index < size_ / 2)
    {
        current = head_;
        for (size_type i = 0; i < index; ++i)
        {
            current = current->next;
        }
    }
    else
    {
        current = tail_;
        for (size_type i = size_ - 1; i > index; --i)
        {
            current = current->previous;
        }
    }
    return current->value;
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

// Удаляем узлы по одному, чтобы не расходовать стек на рекурсивное удаление.
template <class T>
void Deque<T>::clear() noexcept
{
    Node* current = head_;
    while (current)
    {
        Node* next = current->next;
        delete current;
        current = next;
    }
    head_ = nullptr;
    tail_ = nullptr;
    size_ = 0;
}

template <class T>
typename Deque<T>::iterator Deque<T>::begin() noexcept
{
    return {head_, this};
}

template <class T>
typename Deque<T>::iterator Deque<T>::end() noexcept
{
    return {nullptr, this};
}

template <class T>
typename Deque<T>::const_iterator Deque<T>::begin() const noexcept
{
    return {head_, this};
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

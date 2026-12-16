#pragma once
#include "warehouse/exceptions/ContainerException.hpp"
#include <cstddef>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>

namespace warehouse::containers
{
// Самостоятельная двусвязная очередь. Объявления — здесь, определения — в Deque.tpp.
// push/insert сохраняют итераторы; erase/pop инвалидируют удалённые узлы.
// clear/присваивание — все. После swap/move старые итераторы не используются.
// Висячие итераторы не отслеживаются; T должен иметь не бросающий деструктор.
template <class T>
class Deque
{
private:
    struct Node
    {
        T value;
        Node* previous{};
        std::unique_ptr<Node> next;

        template <class... Args>
        explicit Node(Args&&... args);
    };

    // next владеет узлом, previous/tail только наблюдают за ним.
    std::unique_ptr<Node> head_;
    Node* tail_{};
    std::size_t size_{};

    [[noreturn]] void fail(int code, const char* operation) const;

public:
    template <bool Const>
    class Iterator
    {
    private:
        using Pointer = std::conditional_t<Const, const Node*, Node*>;
        Pointer node_{};
        const Deque* owner_{};
        friend class Deque;
        template <bool>
        friend class Iterator;

        Iterator(Pointer node, const Deque* owner);
        void require_node(const char* operation) const;

    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using iterator_concept = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using reference = std::conditional_t<Const, const T&, T&>;
        using pointer = std::conditional_t<Const, const T*, T*>;

        Iterator() = default;
        // Неявное преобразование разрешено только iterator -> const_iterator.
        template <bool Other>
            requires(Const && !Other)
        Iterator(const Iterator<Other>& other);

        reference operator*() const;
        pointer operator->() const;
        Iterator& operator++();
        Iterator operator++(int);
        Iterator& operator--();
        Iterator operator--(int);
        template <bool Other>
        bool operator==(const Iterator<Other>& other) const noexcept;
    };

    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = T&;
    using const_reference = const T&;
    using iterator = Iterator<false>;
    using const_iterator = Iterator<true>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    Deque() = default;
    Deque(const Deque& other)
        requires std::is_copy_constructible_v<T>;
    Deque(Deque&& other) noexcept;
    Deque& operator=(Deque other) noexcept;
    ~Deque();
    void swap(Deque& other) noexcept;

    template <class... Args>
    iterator emplace(const_iterator position, Args&&... args);
    template <class U>
    iterator insert(const_iterator position, U&& value);
    template <class... Args>
    T& emplace_back(Args&&... args);
    template <class... Args>
    T& emplace_front(Args&&... args);
    template <class U>
    void push_back(U&& value);
    template <class U>
    void push_front(U&& value);

    iterator erase(const_iterator position);
    void pop_front();
    void pop_back();
    T& front();
    const T& front() const;
    T& back();
    const T& back() const;
    T& at(size_type index);
    const T& at(size_type index) const;
    bool empty() const noexcept;
    size_type size() const noexcept;
    void clear() noexcept;

    iterator begin() noexcept;
    iterator end() noexcept;
    const_iterator begin() const noexcept;
    const_iterator end() const noexcept;
    const_iterator cbegin() const noexcept;
    const_iterator cend() const noexcept;
    reverse_iterator rbegin() noexcept;
    reverse_iterator rend() noexcept;
    const_reverse_iterator rbegin() const noexcept;
    const_reverse_iterator rend() const noexcept;
    const_reverse_iterator crbegin() const noexcept;
    const_reverse_iterator crend() const noexcept;
};

template <class T>
void swap(Deque<T>& first, Deque<T>& second) noexcept;
} // namespace warehouse::containers

#include "warehouse/containers/Deque.tpp"

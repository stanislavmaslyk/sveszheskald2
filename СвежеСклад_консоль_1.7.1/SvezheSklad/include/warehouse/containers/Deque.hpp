#pragma once
#include "warehouse/containers/Iterator.hpp"
#include "warehouse/exceptions/ContainerException.hpp"
#include <cstddef>
#include <iterator>
#include <type_traits>
#include <utility>

namespace warehouse::containers
{
// Двусвязная очередь: каждый узел хранит элемент и ссылки на соседей.
// Определения шаблонов подключаются из TPP.
// После вставки итераторы остаются действительными; после удаления — кроме удалённого узла.
// После очистки, присваивания, обмена или перемещения старые итераторы использовать нельзя.
// Удалённые узлы не отслеживаются. Деструктор элемента не должен выбрасывать исключения.
template <class T>
class Deque
{
private:
    struct Node
    {
        T value;
        Node* previous{};
        Node* next{};

        template <class... Args>
        explicit Node(Args&&... args);
    };

    // Очередь владеет узлами; связи previous/next не удаляют соседей.
    template <class, bool>
    friend class Iterator;
    Node* head_{};
    Node* tail_{};
    std::size_t size_{};

    [[noreturn]] void fail(int code, const char* operation) const;

public:
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = T&;
    using const_reference = const T&;
    using iterator = Iterator<T, false>;
    using const_iterator = Iterator<T, true>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    Deque() = default;
    Deque(const Deque& other)
        requires std::is_copy_constructible_v<T>;
    Deque(Deque&& other) noexcept;
    Deque& operator=(const Deque& other)
        requires std::is_copy_constructible_v<T>;
    Deque& operator=(Deque&& other) noexcept;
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
    void push_back(const T& value);
    void push_back(T&& value);
    void push_front(const T& value);
    void push_front(T&& value);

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

#pragma once
#include "warehouse/exceptions/ContainerException.hpp"
#include <cstddef>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>

namespace warehouse::containers
{
// Самостоятельная двусвязная очередь, без интерфейсных и предметных зависимостей.
// next владеет узлом; previous/tail — наблюдатели. insert/push сохраняют итераторы,
// erase/pop инвалидируют только удалённые узлы. clear/присваивание — все.
// После swap/move прежние итераторы использовать нельзя. Висячий итератор
// обнаружить без реестра узлов невозможно: время жизни соблюдает вызывающий код.
template <class T> class Deque
{
    struct Node
    {
        T value;
        Node* previous{};
        std::unique_ptr<Node> next;

        template <class... Args> explicit Node(Args&&... args) : value(std::forward<Args>(args)...)
        {
        }
    };

    std::unique_ptr<Node> head_;
    Node* tail_{};
    std::size_t size_{};

    [[noreturn]] void fail(int code, const char* operation) const
    {
        throw exceptions::ContainerException(code, "Недопустимая операция двусторонней очереди", operation,
                                             size_);
    }

public:
    template <bool Const> class Iterator
    {
        using Pointer = std::conditional_t<Const, const Node*, Node*>;
        Pointer node_{};
        const Deque* owner_{};
        friend class Deque;
        template <bool> friend class Iterator;

        Iterator(Pointer node, const Deque* owner) : node_(node), owner_(owner)
        {
        }

        void require_node(const char* operation) const
        {
            if (!node_)
            {
                throw exceptions::ContainerException(exceptions::ContainerIterator,
                                                     "Итератор не указывает на элемент", operation,
                                                     owner_ ? owner_->size() : 0);
            }
        }

    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using iterator_concept = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using reference = std::conditional_t<Const, const T&, T&>;
        using pointer = std::conditional_t<Const, const T*, T*>;
        Iterator() = default;

        // Неявное iterator -> const_iterator необходимо алгоритмам и insert/erase.
        template <bool Other>
            requires(Const && !Other)
        // cppcheck-suppress noExplicitConstructor
        Iterator(const Iterator<Other>& other) : node_(other.node_), owner_(other.owner_)
        {
        }

        reference operator*() const
        {
            require_node("dereference");
            return node_->value;
        }

        pointer operator->() const
        {
            return std::addressof(operator*());
        }

        Iterator& operator++()
        {
            require_node("increment");
            node_ = node_->next.get();
            return *this;
        }

        Iterator operator++(int)
        {
            auto old = *this;
            ++*this;
            return old;
        }

        Iterator& operator--()
        {
            // У end() нет узла, поэтому для --end() хвост берётся у очереди-владельца.
            const auto previous = node_ ? node_->previous : owner_ ? owner_->tail_ : nullptr;
            if (!previous)
            {
                throw exceptions::ContainerException(exceptions::ContainerIterator,
                                                     "Нельзя перейти перед началом очереди", "decrement",
                                                     owner_ ? owner_->size() : 0);
            }
            node_ = previous;
            return *this;
        }

        Iterator operator--(int)
        {
            auto old = *this;
            --*this;
            return old;
        }

        template <bool Other> bool operator==(const Iterator<Other>& other) const noexcept
        {
            return node_ == other.node_ && owner_ == other.owner_;
        }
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

    Deque(Deque&& other) noexcept
    {
        swap(other);
    }

    // Копия параметра создаётся до входа в noexcept-тело: при ошибке прежнее содержимое очереди сохранится.
    Deque& operator=(Deque other) noexcept
    {
        swap(other);
        return *this;
    }

    ~Deque()
    {
        clear();
    }

    void swap(Deque& other) noexcept
    {
        head_.swap(other.head_);
        std::swap(tail_, other.tail_);
        std::swap(size_, other.size_);
    }

    friend void swap(Deque& first, Deque& second) noexcept
    {
        first.swap(second);
    }

    // Сначала конструируем T/узел. Исключение не меняет связи и размер очереди.
    template <class... Args> iterator emplace(const_iterator position, Args&&... args)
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

    template <class U> iterator insert(const_iterator position, U&& value)
    {
        return emplace(position, std::forward<U>(value));
    }

    template <class... Args> T& emplace_back(Args&&... args)
    {
        return *emplace(cend(), std::forward<Args>(args)...);
    }

    template <class... Args> T& emplace_front(Args&&... args)
    {
        return *emplace(cbegin(), std::forward<Args>(args)...);
    }

    template <class U> void push_back(U&& value)
    {
        emplace_back(std::forward<U>(value));
    }

    template <class U> void push_front(U&& value)
    {
        emplace_front(std::forward<U>(value));
    }

    iterator erase(const_iterator position)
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

    void pop_front()
    {
        if (empty())
        {
            fail(exceptions::ContainerEmpty, "pop_front");
        }
        erase(cbegin());
    }

    void pop_back()
    {
        if (empty())
        {
            fail(exceptions::ContainerEmpty, "pop_back");
        }
        erase({tail_, this});
    }

    T& front()
    {
        return const_cast<T&>(std::as_const(*this).front());
    }

    const T& front() const
    {
        if (empty())
        {
            fail(exceptions::ContainerEmpty, "front");
        }
        return head_->value;
    }

    T& back()
    {
        return const_cast<T&>(std::as_const(*this).back());
    }

    const T& back() const
    {
        if (empty())
        {
            fail(exceptions::ContainerEmpty, "back");
        }
        return tail_->value;
    }

    T& at(size_type index)
    {
        return const_cast<T&>(std::as_const(*this).at(index));
    }

    const T& at(size_type index) const
    {
        if (index >= size_)
        {
            fail(exceptions::ContainerIndex, "at");
        }
        // Индексный доступ O(n), начинаем с ближайшего конца.
        return index < size_ / 2 ? *std::next(cbegin(), static_cast<difference_type>(index))
                                 : *std::next(crbegin(), static_cast<difference_type>(size_ - 1 - index));
    }

    bool empty() const noexcept
    {
        return size_ == 0;
    }

    size_type size() const noexcept
    {
        return size_;
    }

    // Отсоединяем next до удаления узла: нет рекурсивного разрушения длинной цепочки.
    void clear() noexcept
    {
        while (head_)
        {
            auto node = std::move(head_);
            head_ = std::move(node->next);
        }
        tail_ = nullptr;
        size_ = 0;
    }

    iterator begin() noexcept
    {
        return {head_.get(), this};
    }

    iterator end() noexcept
    {
        return {nullptr, this};
    }

    const_iterator begin() const noexcept
    {
        return {head_.get(), this};
    }

    const_iterator end() const noexcept
    {
        return {nullptr, this};
    }

    const_iterator cbegin() const noexcept
    {
        return begin();
    }

    const_iterator cend() const noexcept
    {
        return end();
    }

    reverse_iterator rbegin() noexcept
    {
        return reverse_iterator(end());
    }

    reverse_iterator rend() noexcept
    {
        return reverse_iterator(begin());
    }

    const_reverse_iterator rbegin() const noexcept
    {
        return const_reverse_iterator(end());
    }

    const_reverse_iterator rend() const noexcept
    {
        return const_reverse_iterator(begin());
    }

    const_reverse_iterator crbegin() const noexcept
    {
        return rbegin();
    }

    const_reverse_iterator crend() const noexcept
    {
        return rend();
    }
};
} // namespace warehouse::containers

#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <utility>

namespace maistrie {
namespace container {

    template <typename Type, typename Compare = std::less<Type>>
    class PriorityQueue {

    private:
        static constexpr size_t ARITY = 4;

        core::FastVector<Type> data;
        Compare compare;

        inline void siftUp(size_t index, Type&& value) {
            while (index > 0) {
                size_t parent = (index - 1) / ARITY;
                if (!compare(data[parent], value)) {
                    break;
                }
                data[index] = std::move(data[parent]);
                index = parent;
            }
            data[index] = std::move(value);
        }

        inline void siftDown(size_t index, Type&& value) {
            size_t count = data.size();
            size_t hole = index;
            while (true) {
                size_t firstChild = hole * ARITY + 1;
                if (firstChild >= count) {
                    break;
                }
                size_t lastChild = firstChild + ARITY;
                if (lastChild > count) {
                    lastChild = count;
                }
                size_t bestChild = firstChild;
                for (size_t child = firstChild + 1; child < lastChild; ++child) {
                    if (compare(data[bestChild], data[child])) {
                        bestChild = child;
                    }
                }
                data[hole] = std::move(data[bestChild]);
                hole = bestChild;
            }
            while (hole > index) {
                size_t parent = (hole - 1) / ARITY;
                if (!compare(data[parent], value)) {
                    break;
                }
                data[hole] = std::move(data[parent]);
                hole = parent;
            }
            data[hole] = std::move(value);
        }

        inline void heapify() {
            size_t count = data.size();
            if (count < 2) {
                return;
            }
            for (size_t index = count / ARITY;;) {
                Type value = std::move(data[index]);
                siftDown(index, std::move(value));
                if (index == 0) {
                    break;
                }
                --index;
            }
        }

    public:
        PriorityQueue() = default;

        explicit PriorityQueue(Compare comp) : compare(std::move(comp)) {}

        PriorityQueue(std::initializer_list<Type> init, Compare comp = Compare()) :
            data(init), compare(std::move(comp)) {
            heapify();
        }

        template <typename Container>
        PriorityQueue(const Container& container, Compare comp = Compare()) :
            compare(std::move(comp)) {
            data.reserve(container.size());
            for (const auto& item : container) {
                data.pushBack(item);
            }
            heapify();
        }

        inline bool empty() const {
            return data.empty();
        }
        inline size_t size() const {
            return data.size();
        }

        inline void reserve(size_t capacity) {
            data.reserve(capacity);
        }

        inline const Type& top() const {
            MAISTRIE_ASSERT(!empty());
            return data.front();
        }

        inline void push(const Type& value) {
            size_t index = data.size();
            if (index == 0 || !compare(data[(index - 1) / ARITY], value)) {
                data.pushBack(value);
                return;
            }
            Type hole = std::move(data[(index - 1) / ARITY]);
            data.pushBack(std::move(hole));
            siftUp((index - 1) / ARITY, Type(value));
        }

        inline void push(Type&& value) {
            size_t index = data.size();
            if (index == 0 || !compare(data[(index - 1) / ARITY], value)) {
                data.pushBack(std::move(value));
                return;
            }
            Type hole = std::move(data[(index - 1) / ARITY]);
            data.pushBack(std::move(hole));
            siftUp((index - 1) / ARITY, std::move(value));
        }

        template <typename... Args>
        inline void emplace(Args&&... args) {
            push(Type(std::forward<Args>(args)...));
        }

        inline void pop() {
            MAISTRIE_ASSERT(!empty());
            if (data.size() == 1) {
                data.popBack();
                return;
            }
            Type value = std::move(data.back());
            data.popBack();
            siftDown(0, std::move(value));
        }

        inline Type popValue() {
            MAISTRIE_ASSERT(!empty());
            Type topValue = std::move(data.front());
            if (data.size() == 1) {
                data.popBack();
                return topValue;
            }
            Type value = std::move(data.back());
            data.popBack();
            siftDown(0, std::move(value));
            return topValue;
        }

        inline void clear() {
            data.clear();
        }
    };

    template <typename Type>
    using MinHeap = PriorityQueue<Type, std::greater<Type>>;

    template <typename Type>
    using MaxHeap = PriorityQueue<Type, std::less<Type>>;

} // namespace container
} // namespace maistrie

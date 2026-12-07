#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace maistrie {
namespace container {

    template <typename IndexType, typename ValueType>
    class SparseMap {
    public:
        static_assert(
            std::is_integral_v<IndexType> && std::is_unsigned_v<IndexType>,
            "IndexType must be an unsigned integral type."
        );

        class Entry {
        public:
            IndexType key;
            ValueType value;
        };

        using iterator = Entry*;
        using const_iterator = const Entry*;

    private:
        core::FastVector<Entry> dense;
        core::FastVector<IndexType> sparse;
        size_t universeSizeValue;

        inline bool present(IndexType key, size_t& denseIndex) const noexcept {
            denseIndex = sparse[key];
            return denseIndex < dense.size() && dense[denseIndex].key == key;
        }

        inline ValueType& append(IndexType key, ValueType&& value) {
            sparse[key] = static_cast<IndexType>(dense.size());
            dense.pushBack(Entry{key, std::move(value)});
            return dense.back().value;
        }

    public:
        explicit SparseMap(size_t universeSize) : universeSizeValue(universeSize) {
            MAISTRIE_ASSERT(
                universeSize == 0
                || static_cast<uint64_t>(universeSize - 1)
                    <= static_cast<uint64_t>(std::numeric_limits<IndexType>::max())
            );
            sparse.assign(universeSize, IndexType(0));
        }

        ValueType& operator[](IndexType key) {
            MAISTRIE_ASSERT(static_cast<size_t>(key) < universeSizeValue);
            size_t denseIndex;
            if (present(key, denseIndex)) {
                return dense[denseIndex].value;
            }
            return append(key, ValueType());
        }

        void insert(IndexType key, const ValueType& value) {
            MAISTRIE_ASSERT(static_cast<size_t>(key) < universeSizeValue);
            size_t denseIndex;
            if (present(key, denseIndex)) {
                dense[denseIndex].value = value;
                return;
            }
            append(key, ValueType(value));
        }

        void insert(IndexType key, ValueType&& value) {
            MAISTRIE_ASSERT(static_cast<size_t>(key) < universeSizeValue);
            size_t denseIndex;
            if (present(key, denseIndex)) {
                dense[denseIndex].value = std::move(value);
                return;
            }
            append(key, std::move(value));
        }

        template <typename... Arguments>
        ValueType& emplace(IndexType key, Arguments&&... arguments) {
            MAISTRIE_ASSERT(static_cast<size_t>(key) < universeSizeValue);
            ValueType created(std::forward<Arguments>(arguments)...);
            size_t denseIndex;
            if (present(key, denseIndex)) {
                dense[denseIndex].value = std::move(created);
                return dense[denseIndex].value;
            }
            return append(key, std::move(created));
        }

        ValueType* find(IndexType key) {
            MAISTRIE_ASSERT(static_cast<size_t>(key) < universeSizeValue);
            size_t denseIndex;
            return present(key, denseIndex) ? &dense[denseIndex].value : nullptr;
        }

        const ValueType* find(IndexType key) const {
            MAISTRIE_ASSERT(static_cast<size_t>(key) < universeSizeValue);
            size_t denseIndex;
            return present(key, denseIndex) ? &dense[denseIndex].value : nullptr;
        }

        bool erase(IndexType key) {
            MAISTRIE_ASSERT(static_cast<size_t>(key) < universeSizeValue);
            size_t denseIndex;
            if (!present(key, denseIndex)) {
                return false;
            }
            if (denseIndex + 1 != dense.size()) {
                dense[denseIndex] = std::move(dense.back());
                sparse[dense[denseIndex].key] = static_cast<IndexType>(denseIndex);
            }
            dense.popBack();
            return true;
        }

        bool contains(IndexType key) const noexcept {
            MAISTRIE_ASSERT(static_cast<size_t>(key) < universeSizeValue);
            size_t denseIndex;
            return present(key, denseIndex);
        }

        void clear() noexcept {
            dense.clear();
        }

        size_t size() const noexcept {
            return dense.size();
        }

        bool empty() const noexcept {
            return dense.empty();
        }

        size_t universeSize() const noexcept {
            return universeSizeValue;
        }

        iterator begin() {
            return dense.begin();
        }

        iterator end() {
            return dense.end();
        }

        const_iterator begin() const {
            return dense.begin();
        }

        const_iterator end() const {
            return dense.end();
        }
    };

} // namespace container
} // namespace maistrie

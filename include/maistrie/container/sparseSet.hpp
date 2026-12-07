#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace maistrie {
namespace container {

    template <typename IndexType = uint32_t>
    class SparseSet {
    public:
        static_assert(
            std::is_integral_v<IndexType> && std::is_unsigned_v<IndexType>,
            "IndexType must be an unsigned integral type."
        );

        using iterator = IndexType*;
        using const_iterator = const IndexType*;

    private:
        core::FastVector<IndexType> dense;
        core::FastVector<IndexType> sparse;
        size_t universeSizeValue;

    public:
        explicit SparseSet(size_t universeSize) : universeSizeValue(universeSize) {
            MAISTRIE_ASSERT(
                universeSize == 0
                || static_cast<uint64_t>(universeSize - 1)
                    <= static_cast<uint64_t>(std::numeric_limits<IndexType>::max())
            );
            sparse.assign(universeSize, IndexType(0));
        }

        bool insert(IndexType value) {
            MAISTRIE_ASSERT(static_cast<size_t>(value) < universeSizeValue);
            if (contains(value)) {
                return false;
            }
            sparse[value] = static_cast<IndexType>(dense.size());
            dense.pushBack(value);
            return true;
        }

        bool erase(IndexType value) {
            MAISTRIE_ASSERT(static_cast<size_t>(value) < universeSizeValue);
            size_t denseIndex = sparse[value];
            if (denseIndex >= dense.size() || dense[denseIndex] != value) {
                return false;
            }
            IndexType last = dense.back();
            dense[denseIndex] = last;
            sparse[last] = static_cast<IndexType>(denseIndex);
            dense.popBack();
            return true;
        }

        bool contains(IndexType value) const noexcept {
            MAISTRIE_ASSERT(static_cast<size_t>(value) < universeSizeValue);
            size_t denseIndex = sparse[value];
            return denseIndex < dense.size() && dense[denseIndex] == value;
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

        const IndexType& operator[](size_t denseIndex) const {
            MAISTRIE_ASSERT(denseIndex < dense.size());
            return dense[denseIndex];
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

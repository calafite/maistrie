#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "../maths/bits.hpp"
#include "range.hpp"
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <type_traits>
#include <utility>

namespace maistrie {
    namespace ds {

        template <typename Type, typename Functor> class DisjointSparseTable {
          private:
            size_t sizeValue;
            core::FastVector<Type> table;
            Functor combine;

          public:
            template <typename Iter>
            DisjointSparseTable(Iter first, Iter last, Functor combine)
                : sizeValue(static_cast<size_t>(std::distance(first, last))),
                  combine(std::move(combine)) {
                if (sizeValue > 0) {
                    size_t levels = sizeValue <= 1 ? 1
                                                   : (sizeof(size_t) * 8) -
                            static_cast<size_t>(mathematics::countLeadingZeros(sizeValue - 1));
                    if constexpr (std::is_default_constructible_v<Type>) {
                        table.resize(levels * sizeValue);
                    } else {
                        table.assign(levels * sizeValue, *first);
                    }

                    size_t index = 0;
                    for (Iter it = first; it != last; ++it, ++index) {
                        table[index] = *it;
                    }

                    for (size_t level = 1; level < levels; ++level) {
                        size_t halfSpan = size_t(1) << level;
                        size_t step = halfSpan << 1;
                        size_t rowOffset = level * sizeValue;
                        for (size_t mid = halfSpan; mid < sizeValue; mid += step) {
                            table[rowOffset + mid - 1] = table[mid - 1];
                            for (size_t i = mid - 1; i > mid - halfSpan; --i) {
                                table[rowOffset + i - 1] =
                                    this->combine(table[i - 1], table[rowOffset + i]);
                            }

                            size_t rightEnd = std::min(mid + halfSpan, sizeValue);
                            table[rowOffset + mid] = table[mid];
                            for (size_t i = mid + 1; i < rightEnd; ++i) {
                                table[rowOffset + i] =
                                    this->combine(table[rowOffset + i - 1], table[i]);
                            }
                        }
                    }
                }
            }

            template <typename Container, typename = std::enable_if_t<IsRange<Container>::value>>
            DisjointSparseTable(const Container& values, Functor combine)
                : DisjointSparseTable(std::begin(values), std::end(values), std::move(combine)) {}

            [[nodiscard]] Type query(size_t left, size_t right) const {
                MAISTRIE_ASSERT(left <= right);
                MAISTRIE_ASSERT(right < sizeValue);
                if (left == right) {
                    return table[left];
                }
                size_t level = (sizeof(size_t) * 8 - 1) -
                    static_cast<size_t>(mathematics::countLeadingZeros(left ^ right));
                size_t rowOffset = level * sizeValue;
                return combine(table[rowOffset + left], table[rowOffset + right]);
            }

            [[nodiscard]] size_t size() const noexcept {
                return sizeValue;
            }

            [[nodiscard]] bool empty() const noexcept {
                return sizeValue == 0;
            }
        };

        template <typename Container, typename Functor>
        DisjointSparseTable(const Container&, Functor)
            -> DisjointSparseTable<typename Container::value_type, Functor>;

        template <typename Iter, typename Functor>
        DisjointSparseTable(Iter, Iter, Functor)
            -> DisjointSparseTable<typename std::iterator_traits<Iter>::value_type, Functor>;

    } // namespace ds
} // namespace maistrie

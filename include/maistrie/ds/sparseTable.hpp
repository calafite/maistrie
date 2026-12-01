#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "../maths/bits.hpp"
#include "range.hpp"
#include <cstddef>
#include <iterator>
#include <type_traits>
#include <utility>

namespace maistrie {
    namespace ds {

        inline constexpr size_t calculateLog2(size_t value) {
            MAISTRIE_ASSERT(value > 0);
            return (sizeof(size_t) * 8 - 1) -
                static_cast<size_t>(mathematics::countLeadingZeros(value));
        }

        template <typename Type, typename Functor> class SparseTable {

          private:
            size_t sizeValue;
            core::FastVector<Type> table;
            Functor combine;

          public:
            template <typename Iter>
            SparseTable(Iter first, Iter last, Functor combine)
                : sizeValue(static_cast<size_t>(std::distance(first, last))),
                  combine(std::move(combine)) {
                if (sizeValue > 0) {
                    size_t levels = calculateLog2(sizeValue) + 1;
                    table.resize(levels * sizeValue);

                    size_t index = 0;
                    for (Iter it = first; it != last; ++it, ++index) {
                        table[index] = *it;
                    }

                    for (size_t level = 1; level < levels; ++level) {
                        size_t rowOffset = level * sizeValue;
                        size_t prevRowOffset = (level - 1) * sizeValue;
                        size_t halfSpan = size_t(1) << (level - 1);
                        size_t span = size_t(1) << level;
                        for (size_t idx = 0; idx + span <= sizeValue; ++idx) {
                            table[rowOffset + idx] = combine(table[prevRowOffset + idx],
                                                             table[prevRowOffset + idx + halfSpan]);
                        }
                    }
                }
            }

            template <typename Container, typename = std::enable_if_t<IsRange<Container>::value>>
            SparseTable(const Container& values, Functor combine)
                : SparseTable(std::begin(values), std::end(values), std::move(combine)) {}

            Type query(size_t left, size_t right) const {
                MAISTRIE_ASSERT(left <= right);
                MAISTRIE_ASSERT(right < sizeValue);
                size_t level = calculateLog2(right - left + 1);
                size_t rowOffset = level * sizeValue;
                return combine(table[rowOffset + left],
                               table[rowOffset + right - (size_t(1) << level) + 1]);
            }
        };

        template <typename Container, typename Functor>
        SparseTable(const Container&, Functor)
            -> SparseTable<typename Container::value_type, Functor>;

        template <typename Iter, typename Functor>
        SparseTable(Iter, Iter, Functor)
            -> SparseTable<typename std::iterator_traits<Iter>::value_type, Functor>;

    } // namespace ds
} // namespace maistrie

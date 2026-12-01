#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "../maths/bits.hpp"
#include "range.hpp"
#include <cstddef>
#include <iterator>
#include <type_traits>

namespace maistrie {
    namespace ds {

        template <typename Type> class FenwickTree {

          private:
            size_t sizeValue;
            size_t topBit;
            core::FastVector<Type> tree;

          public:
            FenwickTree(size_t count)
                : sizeValue(count),
                  topBit(count == 0 ? 0
                                    : size_t(1)
                                 << ((sizeof(size_t) * 8 - 1) -
                                     static_cast<size_t>(mathematics::countLeadingZeros(count)))),
                  tree(count + 1, Type(0)) {}

            template <typename Iter>
            FenwickTree(Iter first, Iter last)
                : FenwickTree(static_cast<size_t>(std::distance(first, last))) {
                size_t index = 1;
                for (Iter it = first; it != last; ++it, ++index) {
                    tree[index] += *it;
                    size_t nextIndex = index + (index & -index);
                    if (nextIndex <= sizeValue)
                        tree[nextIndex] += tree[index];
                }
            }

            template <typename Container, typename = std::enable_if_t<IsRange<Container>::value>>
            FenwickTree(const Container& values)
                : FenwickTree(std::begin(values), std::end(values)) {}

            Type query(size_t index) const {
                MAISTRIE_ASSERT(index < sizeValue);
                Type sum = Type(0);
                for (size_t current = index + 1; current > 0; current -= current & -current) {
                    sum += tree[current];
                }
                return sum;
            }

            Type query(size_t left, size_t right) const {
                MAISTRIE_ASSERT(left <= right);
                MAISTRIE_ASSERT(right < sizeValue);
                if (left == 0)
                    return query(right);
                return query(right) - query(left - 1);
            }

            void update(size_t index, Type value) {
                MAISTRIE_ASSERT(index < sizeValue);
                for (size_t current = index + 1; current <= sizeValue;
                     current += current & -current) {
                    tree[current] += value;
                }
            }

            void set(size_t index, Type value) {
                MAISTRIE_ASSERT(index < sizeValue);
                update(index, value - query(index, index));
            }

            size_t kth(Type target) const {
                if (sizeValue == 0) {
                    return 0;
                }
                size_t position = 0;

                for (size_t step = topBit; step > 0; step >>= 1) {
                    if (position + step <= sizeValue && tree[position + step] < target) {
                        position += step;
                        target -= tree[position];
                    }
                }

                return position;
            }
        };

        template <typename Container>
        FenwickTree(const Container&) -> FenwickTree<typename Container::value_type>;

        template <typename Iter>
        FenwickTree(Iter, Iter) -> FenwickTree<typename std::iterator_traits<Iter>::value_type>;

    } // namespace ds
} // namespace maistrie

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

        template <typename Type, typename Functor> class SegmentTree {

          private:
            size_t sizeValue;
            size_t treeCapacity;
            core::FastVector<Type> tree;
            Type neutral;
            Functor combine;

          public:
            SegmentTree(size_t count, Type neutral, Functor combine)
                : sizeValue(count),
                  treeCapacity(count == 0
                                   ? 0
                                   : (count == 1 ? 1
                                                 : size_t(1)
                                              << (sizeof(size_t) * 8 -
                                                  static_cast<size_t>(
                                                      mathematics::countLeadingZeros(count - 1))))),
                  tree(2 * treeCapacity, neutral), neutral(neutral), combine(std::move(combine)) {}

            template <typename Iter>
            SegmentTree(Iter first, Iter last, Type neutral, Functor combine)
                : SegmentTree(static_cast<size_t>(std::distance(first, last)), neutral,
                              std::move(combine)) {
                if (sizeValue > 0) {
                    size_t index = 0;
                    for (Iter it = first; it != last; ++it, ++index) {
                        tree[treeCapacity + index] = *it;
                    }
                    for (size_t node = treeCapacity - 1; node > 0; --node) {
                        tree[node] = combine(tree[node << 1], tree[node << 1 | 1]);
                    }
                }
            }

            template <typename Container, typename = std::enable_if_t<IsRange<Container>::value>>
            SegmentTree(const Container& values, Type neutral, Functor combine)
                : SegmentTree(std::begin(values), std::end(values), neutral, std::move(combine)) {}

            void update(size_t index, Type value) {
                MAISTRIE_ASSERT(index < sizeValue);
                size_t position = index + treeCapacity;
                tree[position] = value;
                for (position >>= 1; position > 0; position >>= 1) {
                    tree[position] = combine(tree[position << 1], tree[position << 1 | 1]);
                }
            }

            Type get(size_t index) const {
                MAISTRIE_ASSERT(index < sizeValue);
                return tree[index + treeCapacity];
            }

            Type query(size_t left, size_t right) const {
                MAISTRIE_ASSERT(left <= right);
                MAISTRIE_ASSERT(right < sizeValue);
                Type leftResult = neutral;
                Type rightResult = neutral;
                for (left += treeCapacity, right += treeCapacity + 1; left < right;
                     left >>= 1, right >>= 1) {
                    if (left & 1) {
                        leftResult = combine(leftResult, tree[left++]);
                    }
                    if (right & 1) {
                        rightResult = combine(tree[--right], rightResult);
                    }
                }
                return combine(leftResult, rightResult);
            }

            Type queryAll() const {
                return sizeValue == 0 ? neutral : tree[1];
            }

            template <typename Predicate> size_t maxRight(size_t left, Predicate predicate) const {
                MAISTRIE_ASSERT(left <= sizeValue);
                MAISTRIE_ASSERT(predicate(neutral));
                if (left == sizeValue) {
                    return sizeValue;
                }
                size_t node = left + treeCapacity;
                Type sum = neutral;
                do {
                    while ((node & 1) == 0) {
                        node >>= 1;
                    }
                    if (!predicate(combine(sum, tree[node]))) {
                        while (node < treeCapacity) {
                            node <<= 1;
                            Type combined = combine(sum, tree[node]);
                            if (predicate(combined)) {
                                sum = std::move(combined);
                                ++node;
                            }
                        }
                        return node - treeCapacity;
                    }
                    sum = combine(sum, tree[node]);
                    ++node;
                } while ((node & -node) != node);
                return sizeValue;
            }

            template <typename Predicate> size_t minLeft(size_t right, Predicate predicate) const {
                MAISTRIE_ASSERT(right <= sizeValue);
                MAISTRIE_ASSERT(predicate(neutral));
                if (right == 0) {
                    return 0;
                }
                size_t node = right + treeCapacity;
                Type sum = neutral;
                do {
                    --node;
                    while (node > 1 && (node & 1)) {
                        node >>= 1;
                    }
                    if (!predicate(combine(tree[node], sum))) {
                        while (node < treeCapacity) {
                            node = node << 1 | 1;
                            Type combined = combine(tree[node], sum);
                            if (predicate(combined)) {
                                sum = std::move(combined);
                                --node;
                            }
                        }
                        return node + 1 - treeCapacity;
                    }
                    sum = combine(tree[node], sum);
                } while ((node & -node) != node);
                return 0;
            }
        };

        template <typename Type, typename Functor>
        SegmentTree(size_t, Type, Functor) -> SegmentTree<Type, Functor>;

        template <typename Container, typename Functor>
        SegmentTree(const Container&, typename Container::value_type, Functor)
            -> SegmentTree<typename Container::value_type, Functor>;

        template <typename Iter, typename Functor>
        SegmentTree(Iter, Iter, typename std::iterator_traits<Iter>::value_type, Functor)
            -> SegmentTree<typename std::iterator_traits<Iter>::value_type, Functor>;

    } // namespace ds
} // namespace maistrie

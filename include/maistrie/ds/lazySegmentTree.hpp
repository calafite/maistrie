#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "../maths/bits.hpp"
#include "range.hpp"
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <type_traits>
#include <utility>

namespace maistrie {
    namespace ds {

        template <typename Type, typename LazyType, typename CombineNodeOp, typename ApplyLazyOp,
                  typename ComposeLazyOp>
        class LazySegmentTree {

          private:
            size_t sizeValue;
            size_t treeCapacity;
            size_t logHeight;
            core::FastVector<Type> tree;
            core::FastVector<LazyType> lazy;
            core::FastVector<uint8_t> hasLazy;

            Type neutralNode;
            LazyType neutralLazy;
            CombineNodeOp combineNode;
            ApplyLazyOp applyLazy;
            ComposeLazyOp composeLazy;

          public:
            LazySegmentTree(               //
                size_t count,              //
                Type neutralNode,          //
                LazyType neutralLazy,      //
                CombineNodeOp combineNode, //
                ApplyLazyOp applyLazy,     //
                ComposeLazyOp composeLazy  //
                )
                : sizeValue(count),
                  treeCapacity(count == 0
                                   ? 0
                                   : (count == 1 ? 1
                                                 : size_t(1)
                                              << (sizeof(size_t) * 8 -
                                                  static_cast<size_t>(
                                                      mathematics::countLeadingZeros(count - 1))))),
                  logHeight(treeCapacity > 0
                                ? static_cast<size_t>(mathematics::countTrailingZeros(treeCapacity))
                                : 0),
                  tree(2 * treeCapacity, neutralNode), lazy(treeCapacity, neutralLazy),
                  hasLazy(treeCapacity, 0), neutralNode(neutralNode), neutralLazy(neutralLazy),
                  combineNode(std::move(combineNode)), applyLazy(std::move(applyLazy)),
                  composeLazy(std::move(composeLazy)) {}

            template <typename Iter>
            LazySegmentTree(               //
                Iter first,                //
                Iter last,                 //
                Type neutralNode,          //
                LazyType neutralLazy,      //
                CombineNodeOp combineNode, //
                ApplyLazyOp applyLazy,     //
                ComposeLazyOp composeLazy  //
                )
                : LazySegmentTree(static_cast<size_t>(std::distance(first, last)), neutralNode,
                                  neutralLazy, std::move(combineNode), std::move(applyLazy),
                                  std::move(composeLazy)) {
                if (sizeValue > 0) {
                    size_t index = 0;
                    for (Iter it = first; it != last; ++it, ++index) {
                        tree[treeCapacity + index] = *it;
                    }
                    for (size_t node = treeCapacity - 1; node > 0; --node) {
                        pull(node);
                    }
                }
            }

            template <typename Container, typename = std::enable_if_t<IsRange<Container>::value>>
            LazySegmentTree(               //
                const Container& values,   //
                Type neutralNode,          //
                LazyType neutralLazy,      //
                CombineNodeOp combineNode, //
                ApplyLazyOp applyLazy,     //
                ComposeLazyOp composeLazy  //
                )
                : LazySegmentTree(std::begin(values), std::end(values), neutralNode, neutralLazy,
                                  std::move(combineNode), std::move(applyLazy),
                                  std::move(composeLazy)) {}

            void set(size_t index, const Type& value) {
                MAISTRIE_ASSERT(index < sizeValue);
                size_t position = index + treeCapacity;
                for (size_t height = logHeight; height >= 1; --height) {
                    push(position >> height);
                }
                tree[position] = value;
                for (size_t height = 1; height <= logHeight; ++height) {
                    pull(position >> height);
                }
            }

            Type get(size_t index) {
                MAISTRIE_ASSERT(index < sizeValue);
                size_t position = index + treeCapacity;
                for (size_t height = logHeight; height >= 1; --height) {
                    push(position >> height);
                }
                return tree[position];
            }

            void update(size_t left, size_t right, const LazyType& value) {
                if (sizeValue == 0) {
                    return;
                }
                MAISTRIE_ASSERT(left <= right);
                MAISTRIE_ASSERT(right < sizeValue);

                size_t leftNode = left + treeCapacity;
                size_t rightNode = right + 1 + treeCapacity;

                for (size_t height = logHeight; height >= 1; --height) {
                    if (((leftNode >> height) << height) != leftNode) {
                        push(leftNode >> height);
                    }
                    if (((rightNode >> height) << height) != rightNode) {
                        push((rightNode - 1) >> height);
                    }
                }

                size_t leftScan = leftNode;
                size_t rightScan = rightNode;
                while (leftScan < rightScan) {
                    if (leftScan & 1) {
                        applyNode(leftScan++, value);
                    }
                    if (rightScan & 1) {
                        applyNode(--rightScan, value);
                    }
                    leftScan >>= 1;
                    rightScan >>= 1;
                }

                for (size_t height = 1; height <= logHeight; ++height) {
                    if (((leftNode >> height) << height) != leftNode) {
                        pull(leftNode >> height);
                    }
                    if (((rightNode >> height) << height) != rightNode) {
                        pull((rightNode - 1) >> height);
                    }
                }
            }

            Type query(size_t left, size_t right) {
                if (sizeValue == 0) {
                    return neutralNode;
                }
                MAISTRIE_ASSERT(left <= right);
                MAISTRIE_ASSERT(right < sizeValue);

                size_t leftNode = left + treeCapacity;
                size_t rightNode = right + 1 + treeCapacity;

                for (size_t height = logHeight; height >= 1; --height) {
                    if (((leftNode >> height) << height) != leftNode) {
                        push(leftNode >> height);
                    }
                    if (((rightNode >> height) << height) != rightNode) {
                        push((rightNode - 1) >> height);
                    }
                }

                Type leftResult = neutralNode;
                Type rightResult = neutralNode;
                while (leftNode < rightNode) {
                    if (leftNode & 1) {
                        leftResult = combineNode(leftResult, tree[leftNode++]);
                    }
                    if (rightNode & 1) {
                        rightResult = combineNode(tree[--rightNode], rightResult);
                    }
                    leftNode >>= 1;
                    rightNode >>= 1;
                }

                return combineNode(leftResult, rightResult);
            }

            Type queryAll() const {
                return sizeValue == 0 ? neutralNode : tree[1];
            }

            template <typename Predicate> size_t maxRight(size_t left, Predicate predicate) {
                MAISTRIE_ASSERT(left <= sizeValue);
                MAISTRIE_ASSERT(predicate(neutralNode));
                if (left == sizeValue) {
                    return sizeValue;
                }

                size_t node = left + treeCapacity;
                for (size_t height = logHeight; height >= 1; --height) {
                    push(node >> height);
                }

                Type sum = neutralNode;
                do {
                    while ((node & 1) == 0) {
                        node >>= 1;
                    }
                    if (!predicate(combineNode(sum, tree[node]))) {
                        while (node < treeCapacity) {
                            push(node);
                            node <<= 1;
                            Type combined = combineNode(sum, tree[node]);
                            if (predicate(combined)) {
                                sum = std::move(combined);
                                ++node;
                            }
                        }
                        return node - treeCapacity;
                    }
                    sum = combineNode(sum, tree[node]);
                    ++node;
                } while ((node & -node) != node);

                return sizeValue;
            }

            template <typename Predicate> size_t minLeft(size_t right, Predicate predicate) {
                MAISTRIE_ASSERT(right <= sizeValue);
                MAISTRIE_ASSERT(predicate(neutralNode));
                if (right == 0) {
                    return 0;
                }

                size_t node = right + treeCapacity;
                for (size_t height = logHeight; height >= 1; --height) {
                    push((node - 1) >> height);
                }

                Type sum = neutralNode;
                do {
                    --node;
                    while (node > 1 && (node & 1)) {
                        node >>= 1;
                    }
                    if (!predicate(combineNode(tree[node], sum))) {
                        while (node < treeCapacity) {
                            push(node);
                            node = node << 1 | 1;
                            Type combined = combineNode(tree[node], sum);
                            if (predicate(combined)) {
                                sum = std::move(combined);
                                --node;
                            }
                        }
                        return node + 1 - treeCapacity;
                    }
                    sum = combineNode(tree[node], sum);
                } while ((node & -node) != node);

                return 0;
            }

          private:
            inline void pull(size_t node) {
                tree[node] = combineNode(tree[node << 1], tree[node << 1 | 1]);
            }

            inline void applyNode(size_t node, const LazyType& value) {
                tree[node] = applyLazy(value, tree[node]);
                if (node < treeCapacity) {
                    if (hasLazy[node]) {
                        lazy[node] = composeLazy(value, lazy[node]);
                    } else {
                        lazy[node] = value;
                        hasLazy[node] = 1;
                    }
                }
            }

            inline void push(size_t node) {
                if (hasLazy[node]) {
                    applyNode(node << 1, lazy[node]);
                    applyNode(node << 1 | 1, lazy[node]);
                    hasLazy[node] = 0;
                    lazy[node] = neutralLazy;
                }
            }
        };

        template <typename Type, typename LazyType, typename CombineNodeOp, typename ApplyLazyOp,
                  typename ComposeLazyOp>
        LazySegmentTree(size_t, Type, LazyType, CombineNodeOp, ApplyLazyOp, ComposeLazyOp)
            -> LazySegmentTree<Type, LazyType, CombineNodeOp, ApplyLazyOp, ComposeLazyOp>;

        template <typename Container, typename LazyType, typename CombineNodeOp,
                  typename ApplyLazyOp, typename ComposeLazyOp>
        LazySegmentTree(const Container&, typename Container::value_type, LazyType, CombineNodeOp,
                        ApplyLazyOp, ComposeLazyOp)
            -> LazySegmentTree<typename Container::value_type, LazyType, CombineNodeOp, ApplyLazyOp,
                               ComposeLazyOp>;

        template <typename Iter, typename LazyType, typename CombineNodeOp, typename ApplyLazyOp,
                  typename ComposeLazyOp>
        LazySegmentTree(Iter, Iter, typename std::iterator_traits<Iter>::value_type, LazyType,
                        CombineNodeOp, ApplyLazyOp, ComposeLazyOp)
            -> LazySegmentTree<typename std::iterator_traits<Iter>::value_type, LazyType,
                               CombineNodeOp, ApplyLazyOp, ComposeLazyOp>;

    } // namespace ds
} // namespace maistrie

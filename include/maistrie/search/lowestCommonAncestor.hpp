#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "../ds/sparseTable.hpp"
#include "../maths/bits.hpp"
#include "edgeEndpoint.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <type_traits>
#include <utility>

namespace maistrie {
namespace search {
    template <typename IndexType>
    class BasicLowestCommonAncestor {
    public:
        static_assert(
            std::is_integral_v<IndexType> && std::is_unsigned_v<IndexType>,
            "IndexType must be an unsigned integral type."
        );

    private:
        static constexpr IndexType INDEX_UNVISITED = std::numeric_limits<IndexType>::max();

        template <typename EdgeIterator>
        class StackFrame {
        public:
            size_t node;
            EdgeIterator current;
            EdgeIterator end;
        };

        core::FastVector<IndexType> jumpPointers;
        core::FastVector<uint64_t> rmqTable;
        size_t rmqStride;

        [[nodiscard]] inline uint64_t queryRmq(size_t left, size_t right) const noexcept {
            MAISTRIE_ASSERT(left <= right);
            MAISTRIE_ASSERT(right < rmqStride);
            size_t span = right - left + 1;
            size_t level = (sizeof(size_t) * 8 - 1)
                - static_cast<size_t>(mathematics::countLeadingZeros(span));
            size_t rowOffset = level * rmqStride;
            return std::min(
                rmqTable[rowOffset + left],
                rmqTable[rowOffset + right - (size_t(1) << level) + 1]
            );
        }

        template <typename GraphType>
        void build(size_t root, const GraphType& adjacencyList) {
            using EdgeIterator = decltype(std::begin(std::declval<const GraphType&>()[size_t(0)]));
            core::FastVector<StackFrame<EdgeIterator>> stack;

            size_t timer = 0;
            parents[root] = INDEX_UNVISITED;
            depths[root] = 0;
            jumpPointers[root] = static_cast<IndexType>(root);
            entryTimes[root] = static_cast<IndexType>(timer++);

            auto&& rootAdj = adjacencyList[root];
            stack.pushBack(StackFrame<EdgeIterator>{root, std::begin(rootAdj), std::end(rootAdj)});

            while (!stack.empty()) {
                StackFrame<EdgeIterator>& top = stack.back();
                if (top.current == top.end) {
                    size_t finishedNode = top.node;
                    exitTimes[finishedNode] = static_cast<IndexType>(timer);
                    stack.popBack();
                    if (!stack.empty()) {
                        subtreeSizes[stack.back().node] += subtreeSizes[finishedNode];
                    }
                    continue;
                }

                size_t currentNode = top.node;
                size_t neighbor = getEndpoint(*top.current);
                ++top.current;

                if (entryTimes[neighbor] == INDEX_UNVISITED) {
                    depths[neighbor] =
                        static_cast<IndexType>(static_cast<size_t>(depths[currentNode]) + 1);
                    parents[neighbor] = static_cast<IndexType>(currentNode);
                    entryTimes[neighbor] = static_cast<IndexType>(timer++);

                    size_t firstJump = jumpPointers[currentNode];
                    size_t secondJump = jumpPointers[firstJump];
                    if (static_cast<size_t>(depths[currentNode]) - depths[firstJump]
                        == static_cast<size_t>(depths[firstJump]) - depths[secondJump]) {
                        jumpPointers[neighbor] = static_cast<IndexType>(secondJump);
                    } else {
                        jumpPointers[neighbor] = static_cast<IndexType>(currentNode);
                    }

                    auto&& neighborAdj = adjacencyList[neighbor];
                    stack.pushBack(
                        StackFrame<EdgeIterator>{
                            neighbor,
                            std::begin(neighborAdj),
                            std::end(neighborAdj)
                        }
                    );
                }
            }

            rmqStride = timer;
            size_t levels = ds::calculateLog2(rmqStride) + 1;
            rmqTable.assign(levels * rmqStride, static_cast<uint64_t>(0));
            rmqTable[0] = static_cast<uint64_t>(static_cast<uint32_t>(root));

            for (size_t node = 0; node < nodeCount; ++node) {
                if (parents[node] != INDEX_UNVISITED) {
                    size_t parentNode = parents[node];
                    rmqTable[entryTimes[node]] = (static_cast<uint64_t>(depths[parentNode]) << 32)
                        | static_cast<uint64_t>(static_cast<uint32_t>(parentNode));
                }
            }

            for (size_t level = 1; level < levels; ++level) {
                size_t rowOffset = level * rmqStride;
                size_t prevRowOffset = (level - 1) * rmqStride;
                size_t halfSpan = size_t(1) << (level - 1);
                size_t span = size_t(1) << level;
                for (size_t idx = 0; idx + span <= rmqStride; ++idx) {
                    rmqTable[rowOffset + idx] = std::min(
                        rmqTable[prevRowOffset + idx],
                        rmqTable[prevRowOffset + idx + halfSpan]
                    );
                }
            }
        }

    public:
        static constexpr size_t unvisited = static_cast<size_t>(-1);

        size_t nodeCount;
        size_t rootNode;
        core::FastVector<IndexType> parents;
        core::FastVector<IndexType> depths;
        core::FastVector<IndexType> subtreeSizes;
        core::FastVector<IndexType> entryTimes;
        core::FastVector<IndexType> exitTimes;

        BasicLowestCommonAncestor() : rmqStride(0), nodeCount(0), rootNode(0) {}

        template <typename GraphType>
        BasicLowestCommonAncestor(size_t root, const GraphType& adjacencyList) :
            rmqStride(0), nodeCount(adjacencyList.size()), rootNode(root) {
            MAISTRIE_ASSERT(nodeCount > 0);
            MAISTRIE_ASSERT(rootNode < nodeCount);
            MAISTRIE_ASSERT(nodeCount <= 0xFFFFFFFFULL);
            MAISTRIE_ASSERT(
                static_cast<uint64_t>(nodeCount) < static_cast<uint64_t>(INDEX_UNVISITED)
            );

            parents.assign(nodeCount, INDEX_UNVISITED);
            depths.assign(nodeCount, IndexType(0));
            subtreeSizes.assign(nodeCount, IndexType(1));
            entryTimes.assign(nodeCount, INDEX_UNVISITED);
            exitTimes.assign(nodeCount, INDEX_UNVISITED);
            jumpPointers.assign(nodeCount, INDEX_UNVISITED);

            build(rootNode, adjacencyList);
        }

        [[nodiscard]] size_t lca(size_t first, size_t second) const noexcept {
            MAISTRIE_ASSERT(first < nodeCount);
            MAISTRIE_ASSERT(second < nodeCount);
            size_t left = entryTimes[first];
            size_t right = entryTimes[second];
            if (entryTimes[first] == INDEX_UNVISITED || entryTimes[second] == INDEX_UNVISITED) {
                return unvisited;
            }
            if (first == second) {
                return first;
            }
            if (left > right) {
                std::swap(left, right);
            }
            return static_cast<size_t>(queryRmq(left + 1, right) & 0xFFFFFFFFULL);
        }

        [[nodiscard]] size_t distance(size_t first, size_t second) const noexcept {
            size_t ancestor = lca(first, second);
            if (ancestor == unvisited) {
                return unvisited;
            }
            return static_cast<size_t>(depths[first]) + depths[second]
                - 2 * static_cast<size_t>(depths[ancestor]);
        }

        [[nodiscard]] bool isAncestor(size_t first, size_t second) const noexcept {
            MAISTRIE_ASSERT(first < nodeCount);
            MAISTRIE_ASSERT(second < nodeCount);
            return entryTimes[first] <= entryTimes[second] && entryTimes[second] < exitTimes[first];
        }

        [[nodiscard]] bool onPath(size_t candidate, size_t first, size_t second) const noexcept {
            MAISTRIE_ASSERT(candidate < nodeCount);
            MAISTRIE_ASSERT(first < nodeCount);
            MAISTRIE_ASSERT(second < nodeCount);
            if (entryTimes[candidate] == INDEX_UNVISITED || entryTimes[first] == INDEX_UNVISITED
                || entryTimes[second] == INDEX_UNVISITED) {
                return false;
            }
            return distance(first, candidate) + distance(candidate, second)
                == distance(first, second);
        }

        [[nodiscard]] size_t kthAncestor(size_t node, size_t steps) const noexcept {
            MAISTRIE_ASSERT(node < nodeCount);
            if (entryTimes[node] == INDEX_UNVISITED || steps > depths[node]) {
                return unvisited;
            }
            size_t targetDepth = static_cast<size_t>(depths[node]) - steps;
            while (depths[node] > targetDepth) {
                size_t jumpNode = jumpPointers[node];
                if (depths[jumpNode] >= targetDepth) {
                    node = jumpNode;
                } else {
                    node = parents[node];
                }
            }
            return node;
        }

        [[nodiscard]] size_t
        kthNodeOnPath(size_t from, size_t to, size_t stepIndex) const noexcept {
            size_t ancestor = lca(from, to);
            if (ancestor == unvisited) {
                return unvisited;
            }
            size_t distFrom = static_cast<size_t>(depths[from]) - depths[ancestor];
            size_t totalDist = distFrom + (static_cast<size_t>(depths[to]) - depths[ancestor]);
            if (stepIndex > totalDist) {
                return unvisited;
            }
            if (stepIndex <= distFrom) {
                return kthAncestor(from, stepIndex);
            }
            return kthAncestor(to, totalDist - stepIndex);
        }
    };

    using LowestCommonAncestor = BasicLowestCommonAncestor<size_t>;
    using CompactLowestCommonAncestor = BasicLowestCommonAncestor<uint32_t>;
} // namespace search
} // namespace maistrie

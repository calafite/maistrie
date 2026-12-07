#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "../core/smallVector.hpp"
#include "../search/edgeEndpoint.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace maistrie {
namespace ds {

    template <typename IndexType>
    class BasicHeavyLightDecomposition {
    public:
        static_assert(
            std::is_integral_v<IndexType> && std::is_unsigned_v<IndexType>,
            "IndexType must be an unsigned integral type."
        );

    private:
        static constexpr IndexType INDEX_UNVISITED = std::numeric_limits<IndexType>::max();

        template <typename GraphType>
        void build(const GraphType& adjacencyList) {
            parents.assign(nodeCount, INDEX_UNVISITED);
            depths.assign(nodeCount, IndexType(0));
            subtreeSizes.assign(nodeCount, IndexType(1));
            heavyChild.assign(nodeCount, INDEX_UNVISITED);
            head.assign(nodeCount, INDEX_UNVISITED);
            position.assign(nodeCount, IndexType(0));
            inversePosition.assign(nodeCount, IndexType(0));

            core::FastVector<size_t> order;
            order.reserve(nodeCount);
            order.pushBack(rootNode);

            for (size_t queueHead = 0; queueHead < order.size(); ++queueHead) {
                size_t u = order[queueHead];
                for (const auto& edge : adjacencyList[u]) {
                    size_t v = search::getEndpoint(edge);
                    if (v != parents[u]) {
                        parents[v] = static_cast<IndexType>(u);
                        depths[v] = static_cast<IndexType>(static_cast<size_t>(depths[u]) + 1);
                        order.pushBack(v);
                    }
                }
            }

            for (size_t i = order.size(); i-- > 0;) {
                size_t u = order[i];
                size_t maxChildSize = 0;
                for (const auto& edge : adjacencyList[u]) {
                    size_t v = search::getEndpoint(edge);
                    if (v != parents[u]) {
                        subtreeSizes[u] += subtreeSizes[v];
                        if (subtreeSizes[v] > maxChildSize) {
                            maxChildSize = subtreeSizes[v];
                            heavyChild[u] = static_cast<IndexType>(v);
                        }
                    }
                }
            }

            core::FastVector<size_t> stack;
            stack.reserve(nodeCount);
            head[rootNode] = static_cast<IndexType>(rootNode);
            stack.pushBack(rootNode);
            size_t timer = 0;

            while (!stack.empty()) {
                size_t u = stack.back();
                stack.popBack();

                position[u] = static_cast<IndexType>(timer);
                inversePosition[timer] = static_cast<IndexType>(u);
                ++timer;

                for (const auto& edge : adjacencyList[u]) {
                    size_t v = search::getEndpoint(edge);
                    if (v != parents[u] && v != heavyChild[u]) {
                        head[v] = static_cast<IndexType>(v);
                        stack.pushBack(v);
                    }
                }

                if (heavyChild[u] != INDEX_UNVISITED) {
                    size_t heavy = heavyChild[u];
                    head[heavy] = head[u];
                    stack.pushBack(heavy);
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
        core::FastVector<IndexType> heavyChild;
        core::FastVector<IndexType> head;
        core::FastVector<IndexType> position;
        core::FastVector<IndexType> inversePosition;

        BasicHeavyLightDecomposition() : nodeCount(0), rootNode(unvisited) {}

        template <typename GraphType>
        BasicHeavyLightDecomposition(size_t root, const GraphType& adjacencyList) :
            nodeCount(adjacencyList.size()), rootNode(root) {
            MAISTRIE_ASSERT(root < nodeCount);
            MAISTRIE_ASSERT(
                static_cast<uint64_t>(nodeCount) < static_cast<uint64_t>(INDEX_UNVISITED)
            );
            build(adjacencyList);
        }

        [[nodiscard]] size_t lca(size_t first, size_t second) const noexcept {
            MAISTRIE_ASSERT(first < nodeCount && second < nodeCount);
            while (head[first] != head[second]) {
                if (depths[head[first]] < depths[head[second]]) {
                    std::swap(first, second);
                }
                first = parents[head[first]];
            }
            return depths[first] < depths[second] ? first : second;
        }

        [[nodiscard]] size_t distance(size_t first, size_t second) const noexcept {
            size_t ancestor = lca(first, second);
            return (static_cast<size_t>(depths[first]) - depths[ancestor])
                + (static_cast<size_t>(depths[second]) - depths[ancestor]);
        }

        [[nodiscard]] bool isAncestor(size_t first, size_t second) const noexcept {
            MAISTRIE_ASSERT(first < nodeCount && second < nodeCount);
            return position[first] <= position[second]
                && static_cast<size_t>(position[second])
                < static_cast<size_t>(position[first]) + subtreeSizes[first];
        }

        [[nodiscard]] size_t kthAncestor(size_t node, size_t steps) const noexcept {
            MAISTRIE_ASSERT(node < nodeCount);
            if (steps > depths[node]) {
                return unvisited;
            }
            while (steps > 0) {
                size_t chainOffset = position[node] - position[head[node]];
                if (steps <= chainOffset) {
                    return inversePosition[position[node] - steps];
                }
                steps -= chainOffset + 1;
                node = parents[head[node]];
            }
            return node;
        }

        [[nodiscard]] size_t kthNodeOnPath( //
                size_t from,                    //
                size_t to,                      //
                size_t stepIndex                //
            ) const noexcept {
            size_t ancestor = lca(from, to);
            size_t distUp = depths[from] - depths[ancestor];
            size_t distDown = depths[to] - depths[ancestor];
            if (stepIndex > distUp + distDown) {
                return unvisited;
            }
            if (stepIndex <= distUp) {
                return kthAncestor(from, stepIndex);
            }
            return kthAncestor(to, distUp + distDown - stepIndex);
        }

        [[nodiscard]] std::pair<size_t, size_t> subtreeInterval(size_t node) const noexcept {
            MAISTRIE_ASSERT(node < nodeCount);
            return {
                static_cast<size_t>(position[node]),
                static_cast<size_t>(position[node]) + subtreeSizes[node] - 1
            };
        }

        template <typename Callback>
            void forEachPathInterval( //
                size_t first,         //
                size_t second,        //
                Callback&& callback,  //
                bool edgeValues = false) const {
            MAISTRIE_ASSERT(first < nodeCount && second < nodeCount);
            while (head[first] != head[second]) {
                if (depths[head[first]] < depths[head[second]]) {
                    std::swap(first, second);
                }
                callback(
                    static_cast<size_t>(position[head[first]]),
                    static_cast<size_t>(position[first])
                );
                first = parents[head[first]];
            }
            if (depths[first] > depths[second]) {
                std::swap(first, second);
            }
            if (edgeValues) {
                if (first != second) {
                    callback(
                        static_cast<size_t>(position[first]) + 1,
                        static_cast<size_t>(position[second])
                    );
                }
            } else {
                callback(
                    static_cast<size_t>(position[first]),
                    static_cast<size_t>(position[second])
                );
            }
        }

        template <typename Callback>
            void forEachDirectedPathInterval( //
                size_t from,                  //
                size_t to,                    //
                Callback&& callback,          //
                bool edgeValues = false) const {
            MAISTRIE_ASSERT(from < nodeCount && to < nodeCount);
            core::SmallVector<std::pair<size_t, size_t>, 16> downSegments;
            while (head[from] != head[to]) {
                if (depths[head[from]] >= depths[head[to]]) {
                    callback(
                        static_cast<size_t>(position[head[from]]),
                        static_cast<size_t>(position[from]),
                        true
                    );
                    from = parents[head[from]];
                } else {
                    downSegments.pushBack(
                        {static_cast<size_t>(position[head[to]]), static_cast<size_t>(position[to])}
                    );
                    to = parents[head[to]];
                }
            }
            if (depths[from] > depths[to]) {
                size_t left = edgeValues ? static_cast<size_t>(position[to]) + 1
                                         : static_cast<size_t>(position[to]);
                if (left <= position[from]) {
                    callback(left, static_cast<size_t>(position[from]), true);
                }
            } else if (depths[to] > depths[from]) {
                size_t left = edgeValues ? static_cast<size_t>(position[from]) + 1
                                         : static_cast<size_t>(position[from]);
                if (left <= position[to]) {
                    downSegments.pushBack({left, static_cast<size_t>(position[to])});
                }
            } else if (!edgeValues) {
                callback(
                    static_cast<size_t>(position[from]),
                    static_cast<size_t>(position[from]),
                    false
                );
            }
            for (size_t i = downSegments.size(); i-- > 0;) {
                callback(downSegments[i].first, downSegments[i].second, false);
            }
        }

        template <typename ValueContainer>
        auto permuteValues(const ValueContainer& values) const {
            using ValueType = std::decay_t<decltype(values[size_t(0)])>;
            MAISTRIE_ASSERT(values.size() == nodeCount);
            core::FastVector<ValueType> result(nodeCount);
            for (size_t u = 0; u < nodeCount; ++u) {
                result[position[u]] = values[u];
            }
            return result;
        }
    };

    using HeavyLightDecomposition = BasicHeavyLightDecomposition<size_t>;
    using CompactHeavyLightDecomposition = BasicHeavyLightDecomposition<uint32_t>;

} // namespace ds
} // namespace maistrie

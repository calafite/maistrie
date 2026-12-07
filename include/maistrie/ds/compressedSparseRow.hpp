#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace maistrie {
namespace ds {
    template <typename WeightType = void, typename IndexType = size_t>
    class CSRGraph {
    public:
        static_assert(
            std::is_integral_v<IndexType> && std::is_unsigned_v<IndexType>,
            "IndexType must be an unsigned integral type."
        );

        static constexpr bool isWeighted = !std::is_same_v<WeightType, void>;
        using EdgeType =
            std::conditional_t<isWeighted, std::pair<IndexType, WeightType>, IndexType>;

        size_t nodeCount;
        size_t edgeCount;
        core::FastVector<size_t> offsets;
        core::FastVector<EdgeType> edges;

        CSRGraph() : nodeCount(0), edgeCount(0) {}

        template <typename Dummy = void>
        CSRGraph(
            size_t vertices,
            const core::FastVector<std::pair<size_t, size_t>>& edgeList,
            bool bidirectional = true
        ) :
            nodeCount(vertices) {
            static_assert(!isWeighted, "Use the weighted constructor for weighted graphs.");
            MAISTRIE_ASSERT(
                vertices == 0
                || static_cast<uint64_t>(vertices - 1)
                    <= static_cast<uint64_t>(std::numeric_limits<IndexType>::max())
            );

            edgeCount = edgeList.size() * (bidirectional ? 2 : 1);
            offsets.assign(nodeCount + 1, 0);
            edges.assign(edgeCount, 0);

            for (const auto& edge : edgeList) {
                offsets[edge.first]++;
                if (bidirectional)
                    offsets[edge.second]++;
            }

            size_t currentOffset = 0;
            for (size_t i = 0; i < nodeCount; ++i) {
                size_t degree = offsets[i];
                offsets[i] = currentOffset;
                currentOffset += degree;
            }
            offsets[nodeCount] = currentOffset;

            core::FastVector<size_t> current(offsets.begin(), nodeCount);
            for (const auto& edge : edgeList) {
                edges[current[edge.first]++] = static_cast<IndexType>(edge.second);
                if (bidirectional) {
                    edges[current[edge.second]++] = static_cast<IndexType>(edge.first);
                }
            }
        }

        template <typename Dummy = void>
            CSRGraph(                     //
                size_t vertices,          //
                const core::FastVector<   //
                    std::pair<            //
                        std::pair<        //
                            size_t,       //
                            size_t        //
                            >,            //
                        WeightType>       //
                    >& edgeList,          //
                bool bidirectional = true //
                )
                : nodeCount(vertices) {
            static_assert(isWeighted, "Use the unweighted constructor for unweighted graphs.");
            MAISTRIE_ASSERT(
                vertices == 0
                || static_cast<uint64_t>(vertices - 1)
                    <= static_cast<uint64_t>(std::numeric_limits<IndexType>::max())
            );

            edgeCount = edgeList.size() * (bidirectional ? 2 : 1);
            offsets.assign(nodeCount + 1, 0);

            if constexpr (std::is_trivially_constructible_v<WeightType>) {
                edges.resize(edgeCount);
            } else {
                edges.assign(edgeCount, EdgeType{IndexType(0), WeightType()});
            }

            for (const auto& edge : edgeList) {
                offsets[edge.first.first]++;
                if (bidirectional)
                    offsets[edge.first.second]++;
            }

            size_t currentOffset = 0;
            for (size_t i = 0; i < nodeCount; ++i) {
                size_t degree = offsets[i];
                offsets[i] = currentOffset;
                currentOffset += degree;
            }
            offsets[nodeCount] = currentOffset;

            core::FastVector<size_t> current(offsets.begin(), nodeCount);
            for (const auto& edge : edgeList) {
                size_t u = edge.first.first;
                size_t v = edge.first.second;
                WeightType w = edge.second;

                edges[current[u]++] = EdgeType{static_cast<IndexType>(v), w};
                if (bidirectional) {
                    edges[current[v]++] = EdgeType{static_cast<IndexType>(u), w};
                }
            }
        }

        class AdjacencyList {
        public:
            const EdgeType* beginPtr;
            const EdgeType* endPtr;

            [[nodiscard]] inline const EdgeType* begin() const noexcept {
                return beginPtr;
            }
            [[nodiscard]] inline const EdgeType* end() const noexcept {
                return endPtr;
            }
            [[nodiscard]] inline size_t size() const noexcept {
                return endPtr - beginPtr;
            }
        };

        [[nodiscard]] inline AdjacencyList operator[](size_t node) const noexcept {
            MAISTRIE_ASSERT(node < nodeCount);
            return AdjacencyList{edges.data() + offsets[node], edges.data() + offsets[node + 1]};
        }

        [[nodiscard]] inline size_t getDegree(size_t node) const noexcept {
            MAISTRIE_ASSERT(node < nodeCount);
            return offsets[node + 1] - offsets[node];
        }

        [[nodiscard]] inline size_t size() const noexcept {
            return nodeCount;
        }
    };

    template <typename WeightType = void>
    using CompactCSRGraph = CSRGraph<WeightType, uint32_t>;
} // namespace ds
} // namespace maistrie

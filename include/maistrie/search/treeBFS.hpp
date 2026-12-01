#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "edgeEndpoint.hpp"
#include <cstddef>

namespace maistrie {
    namespace search {

        template <typename GraphType> class TreeBreadthFirstSearch {
          public:
            static constexpr size_t unvisited = static_cast<size_t>(-1);

            core::FastVector<size_t> parents;
            core::FastVector<size_t> depths;
            core::FastVector<size_t> order;

            TreeBreadthFirstSearch(size_t root, const GraphType& adjacencyList) {
                size_t nodeCount = adjacencyList.size();
                MAISTRIE_ASSERT(root < nodeCount);

                parents.assign(nodeCount, unvisited);
                depths.assign(nodeCount, 0);
                order.reserve(nodeCount);

                order.pushBack(root);

                for (size_t head = 0; head < order.size(); ++head) {
                    size_t current = order[head];
                    for (const auto& edge : adjacencyList[current]) {
                        size_t neighbor = getEndpoint(edge);
                        if (neighbor != parents[current]) {
                            parents[neighbor] = current;
                            depths[neighbor] = depths[current] + 1;
                            order.pushBack(neighbor);
                        }
                    }
                }
            }

            core::FastVector<size_t> getPath(size_t target) const {
                MAISTRIE_ASSERT(target < parents.size());

                if (parents[target] == unvisited && order.size() > 0 && order[0] != target) {
                    return {};
                }

                core::FastVector<size_t> path;
                for (size_t current = target; current != unvisited; current = parents[current]) {
                    path.pushBack(current);
                }

                path.reverse();
                return path;
            }
        };

    } // namespace search
} // namespace maistrie

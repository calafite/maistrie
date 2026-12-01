#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "edgeEndpoint.hpp"
#include <cstddef>

namespace maistrie {
    namespace search {

        template <typename GraphType> class GraphBreadthFirstSearch {
          public:
            static constexpr size_t unvisited = static_cast<size_t>(-1);

            core::FastVector<size_t> distances;
            core::FastVector<size_t> parents;

            GraphBreadthFirstSearch(size_t start, //
                                    const GraphType& adjacencyList,
                                    bool recordPaths = false //
            ) {
                size_t nodeCount = adjacencyList.size();
                MAISTRIE_ASSERT(start < nodeCount);

                distances.assign(nodeCount, unvisited);
                if (recordPaths) {
                    parents.assign(nodeCount, unvisited);
                }

                core::FastVector<size_t> queue;
                queue.reserve(nodeCount);

                distances[start] = 0;
                queue.pushBack(start);

                for (size_t head = 0; head < queue.size(); ++head) {
                    size_t current = queue[head];
                    for (const auto& edge : adjacencyList[current]) {
                        size_t neighbor = getEndpoint(edge);
                        if (distances[neighbor] == unvisited) {
                            distances[neighbor] = distances[current] + 1;
                            if (recordPaths)
                                parents[neighbor] = current;
                            queue.pushBack(neighbor);
                        }
                    }
                }
            }

            GraphBreadthFirstSearch(const core::FastVector<size_t>& starts, //
                                    const GraphType& adjacencyList,
                                    bool recordPaths = false //
            ) {
                size_t nodeCount = adjacencyList.size();
                distances.assign(nodeCount, unvisited);
                if (recordPaths) {
                    parents.assign(nodeCount, unvisited);
                }

                core::FastVector<size_t> queue;
                queue.reserve(nodeCount);

                for (size_t start : starts) {
                    MAISTRIE_ASSERT(start < nodeCount);
                    if (distances[start] == unvisited) {
                        distances[start] = 0;
                        queue.pushBack(start);
                    }
                }

                for (size_t head = 0; head < queue.size(); ++head) {
                    size_t current = queue[head];
                    for (const auto& edge : adjacencyList[current]) {
                        size_t neighbor = getEndpoint(edge);
                        if (distances[neighbor] == unvisited) {
                            distances[neighbor] = distances[current] + 1;
                            if (recordPaths)
                                parents[neighbor] = current;
                            queue.pushBack(neighbor);
                        }
                    }
                }
            }

            core::FastVector<size_t> getPath(size_t target) const {
                MAISTRIE_ASSERT(
                    !parents.empty() &&
                    "Paths were not tracked. Initialize the GraphBreadthFirstSearch class with "
                    "recordPaths = true.");
                MAISTRIE_ASSERT(target < distances.size());

                if (distances[target] == unvisited)
                    return {};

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

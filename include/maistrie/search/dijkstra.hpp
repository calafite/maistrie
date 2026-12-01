#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "edgeEndpoint.hpp"
#include <cstddef>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

namespace maistrie {
    namespace search {

        template <typename WeightType,
                  typename GraphType =
                      core::FastVector<core::FastVector<std::pair<size_t, WeightType>>>>
        class Dijkstra {
          public:
            static constexpr size_t unvisited = static_cast<size_t>(-1);

            core::FastVector<WeightType> distances;
            core::FastVector<size_t> parents;
            WeightType unreachable;

            Dijkstra(size_t start,                                                        //
                     const GraphType& adjacencyList,                                      //
                     bool recordPaths = false,                                            //
                     WeightType unreachableValue = std::numeric_limits<WeightType>::max() //
                     )                                                                    //
                : unreachable(unreachableValue) {
                size_t nodeCount = adjacencyList.size();
                MAISTRIE_ASSERT(start < nodeCount);

                distances.assign(nodeCount, unreachable);
                if (recordPaths) {
                    parents.assign(nodeCount, unvisited);
                }

                using State = std::pair<WeightType, size_t>;
                std::priority_queue<State, std::vector<State>, std::greater<State>> queue;

                distances[start] = WeightType(0);
                queue.push({WeightType(0), start});

                while (!queue.empty()) {
                    State top = queue.top();
                    queue.pop();

                    WeightType currentDist = top.first;
                    size_t current = top.second;

                    if (currentDist > distances[current])
                        continue;

                    for (const auto& edge : adjacencyList[current]) {
                        size_t neighbor = getEndpoint(edge);
                        WeightType weight = edge.second;

                        WeightType newDist = currentDist + weight;
                        if (newDist < distances[neighbor]) {
                            distances[neighbor] = newDist;
                            if (recordPaths)
                                parents[neighbor] = current;
                            queue.push({newDist, neighbor});
                        }
                    }
                }
            }

            Dijkstra(const core::FastVector<size_t>& starts,                              //
                     const GraphType& adjacencyList,                                      //
                     bool recordPaths = false,                                            //
                     WeightType unreachableValue = std::numeric_limits<WeightType>::max() //
                     )                                                                    //
                : unreachable(unreachableValue) {

                size_t nodeCount = adjacencyList.size();

                distances.assign(nodeCount, unreachable);
                if (recordPaths) {
                    parents.assign(nodeCount, unvisited);
                }

                using State = std::pair<WeightType, size_t>;
                std::priority_queue<State, std::vector<State>, std::greater<State>> queue;

                for (size_t start : starts) {
                    MAISTRIE_ASSERT(start < nodeCount);
                    if (distances[start] == unreachable) {
                        distances[start] = WeightType(0);
                        queue.push({WeightType(0), start});
                    }
                }

                while (!queue.empty()) {
                    State top = queue.top();
                    queue.pop();

                    WeightType currentDist = top.first;
                    size_t current = top.second;

                    if (currentDist > distances[current])
                        continue;

                    for (const auto& edge : adjacencyList[current]) {
                        size_t neighbor = getEndpoint(edge);
                        WeightType weight = edge.second;

                        WeightType newDist = currentDist + weight;
                        if (newDist < distances[neighbor]) {
                            distances[neighbor] = newDist;
                            if (recordPaths)
                                parents[neighbor] = current;
                            queue.push({newDist, neighbor});
                        }
                    }
                }
            }

            core::FastVector<size_t> getPath(size_t target) const {
                MAISTRIE_ASSERT(
                    !parents.empty() &&
                    "Paths were not tracked. Initialize the Dijkstra class with recordPaths = "
                    "true.");
                MAISTRIE_ASSERT(target < distances.size());

                if (distances[target] == unreachable)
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

#pragma once

#include "../container/radixHeap.hpp"
#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "edgeEndpoint.hpp"
#include <cstddef>
#include <limits>
#include <type_traits>
#include <utility>

namespace maistrie {
namespace search {

    template <
        typename WeightType,
        typename GraphType = core::FastVector<core::FastVector<std::pair<size_t, WeightType>>>>
    class Dijkstra {
    private:
        using State = std::pair<WeightType, size_t>;

        class FourAryMinHeap {
        private:
            core::FastVector<State> data;

        public:
            bool empty() const noexcept {
                return data.empty();
            }

            void push(State value) {
                size_t index = data.size();
                if (index == 0) {
                    data.pushBack(std::move(value));
                    return;
                }

                size_t parent = (index - 1) >> 2;
                if (!(value < data[parent])) {
                    data.pushBack(std::move(value));
                    return;
                }

                State parentValue = std::move(data[parent]);
                data.pushBack(std::move(parentValue));
                index = parent;
                while (index > 0) {
                    parent = (index - 1) >> 2;
                    if (!(value < data[parent])) {
                        break;
                    }
                    data[index] = std::move(data[parent]);
                    index = parent;
                }
                data[index] = std::move(value);
            }

            State popMin() {
                MAISTRIE_ASSERT(!data.empty());
                State minValue = std::move(data[0]);
                if (data.size() == 1) {
                    data.popBack();
                    return minValue;
                }

                State item = std::move(data.back());
                data.popBack();

                size_t count = data.size();
                size_t index = 0;
                while (true) {
                    size_t firstChild = (index << 2) + 1;
                    if (firstChild >= count) {
                        break;
                    }

                    size_t lastChild = firstChild + 4;
                    if (lastChild > count) {
                        lastChild = count;
                    }

                    size_t bestChild = firstChild;
                    for (size_t child = firstChild + 1; child < lastChild; ++child) {
                        if (data[child] < data[bestChild]) {
                            bestChild = child;
                        }
                    }

                    if (!(data[bestChild] < item)) {
                        break;
                    }

                    data[index] = std::move(data[bestChild]);
                    index = bestChild;
                }

                data[index] = std::move(item);
                return minValue;
            }
        };

        static constexpr bool USE_RADIX_HEAP =
            std::is_integral_v<WeightType> && std::is_unsigned_v<WeightType>;

        using QueueType = std::
            conditional_t<USE_RADIX_HEAP, container::RadixHeap<WeightType, size_t>, FourAryMinHeap>;

        static void pushState(QueueType& queue, WeightType distance, size_t node) {
            if constexpr (USE_RADIX_HEAP) {
                queue.push(distance, node);
            } else {
                queue.push({distance, node});
            }
        }

        static State popState(QueueType& queue) {
            if constexpr (USE_RADIX_HEAP) {
                return queue.pop();
            } else {
                return queue.popMin();
            }
        }

        void run(QueueType& queue, const GraphType& adjacencyList, bool recordPaths) {
            while (!queue.empty()) {
                State top = popState(queue);
                WeightType currentDist = top.first;
                size_t current = top.second;

                if (currentDist > distances[current]) {
                    continue;
                }

                for (const auto& edge : adjacencyList[current]) {
                    size_t neighbor = getEndpoint(edge);
                    WeightType weight = edge.second;

                    WeightType newDist = currentDist + weight;
                    if (newDist < distances[neighbor]) {
                        distances[neighbor] = newDist;
                        if (recordPaths) {
                            parents[neighbor] = current;
                        }
                        pushState(queue, newDist, neighbor);
                    }
                }
            }
        }

    public:
        static constexpr size_t unvisited = static_cast<size_t>(-1);

        core::FastVector<WeightType> distances;
        core::FastVector<size_t> parents;
        WeightType unreachable;

        Dijkstra(
            size_t start,                                                        //
            const GraphType& adjacencyList,                                      //
            bool recordPaths = false,                                            //
            WeightType unreachableValue = std::numeric_limits<WeightType>::max() //
        )                                                                        //
            :
            unreachable(unreachableValue) {
            size_t nodeCount = adjacencyList.size();
            MAISTRIE_ASSERT(start < nodeCount);

            distances.assign(nodeCount, unreachable);
            if (recordPaths) {
                parents.assign(nodeCount, unvisited);
            }

            QueueType queue;
            distances[start] = WeightType(0);
            pushState(queue, WeightType(0), start);
            run(queue, adjacencyList, recordPaths);
        }

        Dijkstra(
            const core::FastVector<size_t>& starts,                              //
            const GraphType& adjacencyList,                                      //
            bool recordPaths = false,                                            //
            WeightType unreachableValue = std::numeric_limits<WeightType>::max() //
        )                                                                        //
            :
            unreachable(unreachableValue) {
            size_t nodeCount = adjacencyList.size();

            distances.assign(nodeCount, unreachable);
            if (recordPaths) {
                parents.assign(nodeCount, unvisited);
            }

            QueueType queue;
            for (size_t start : starts) {
                MAISTRIE_ASSERT(start < nodeCount);
                if (distances[start] == unreachable) {
                    distances[start] = WeightType(0);
                    pushState(queue, WeightType(0), start);
                }
            }

            run(queue, adjacencyList, recordPaths);
        }

        core::FastVector<size_t> getPath(size_t target) const {
            MAISTRIE_ASSERT(
                !parents.empty()
                && "Paths were not tracked. Initialize the Dijkstra class with recordPaths = "
                   "true."
            );
            MAISTRIE_ASSERT(target < distances.size());

            if (distances[target] == unreachable) {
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

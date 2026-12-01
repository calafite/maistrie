#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace maistrie {
    namespace search {

        template <typename FlowType = long long, typename CostType = long long>
        class MinCostMaxFlow {
          private:
            class InternalEdge {
              public:
                uint32_t to;
                FlowType residual;
                CostType cost;
            };

            class FourAryMinHeap {
              private:
                using State = std::pair<CostType, uint32_t>;
                core::FastVector<State> data;

              public:
                void clear() {
                    data.clear();
                }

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

            static constexpr size_t invalidSource = static_cast<size_t>(-1);

            size_t nodeCountValue = 0;
            bool isDirty = false;
            bool hasNegativeCost = false;
            bool potentialsInitialized = false;
            bool hasSolved = false;
            size_t potentialSource = invalidSource;
            core::FastVector<InternalEdge> edges;
            core::FastVector<FlowType> edgeCapacity;
            core::FastVector<uint32_t> offsets;
            core::FastVector<uint32_t> adjacency;
            core::FastVector<uint32_t> writeCursor;
            core::FastVector<CostType> potentials;
            core::FastVector<CostType> distances;
            core::FastVector<uint32_t> parentEdge;
            core::FastVector<uint8_t> visited;
            core::FastVector<uint8_t> inQueue;
            core::FastVector<uint32_t> spfaQueue;
            FourAryMinHeap heap;

            void ensureCsr() {
                if (!isDirty && offsets.size() == nodeCountValue + 1) {
                    return;
                }
                offsets.assign(nodeCountValue + 1, 0);
                size_t totalHalfEdges = edges.size();
                for (size_t i = 0; i < totalHalfEdges; ++i) {
                    ++offsets[edges[i ^ 1].to + 1];
                }
                for (size_t u = 0; u < nodeCountValue; ++u) {
                    offsets[u + 1] += offsets[u];
                }
                writeCursor.resize(nodeCountValue);
                if (nodeCountValue > 0) {
                    std::copy_n(offsets.data(), nodeCountValue, writeCursor.data());
                }
                adjacency.resize(totalHalfEdges);
                for (size_t i = 0; i < totalHalfEdges; ++i) {
                    uint32_t from = edges[i ^ 1].to;
                    adjacency[writeCursor[from]++] = static_cast<uint32_t>(i);
                }
                isDirty = false;
            }

            void initializePotentials(size_t source) {
                if (!hasNegativeCost) {
                    potentials.assign(nodeCountValue, CostType(0));
                    potentialsInitialized = true;
                    potentialSource = source;
                    return;
                }

                constexpr CostType inf = std::numeric_limits<CostType>::max();
                potentials.assign(nodeCountValue, inf);
                inQueue.assign(nodeCountValue, 0);
                spfaQueue.resize(nodeCountValue);

                size_t head = 0;
                size_t tail = 0;
                size_t queueSize = 0;

                potentials[source] = CostType(0);
                spfaQueue[tail] = static_cast<uint32_t>(source);
                tail = (tail + 1 == nodeCountValue) ? 0 : tail + 1;
                ++queueSize;
                inQueue[source] = 1;

                while (queueSize > 0) {
                    uint32_t u = spfaQueue[head];
                    head = (head + 1 == nodeCountValue) ? 0 : head + 1;
                    --queueSize;
                    inQueue[u] = 0;

                    CostType distU = potentials[u];
                    uint32_t endArc = offsets[u + 1];
                    for (uint32_t arc = offsets[u]; arc < endArc; ++arc) {
                        uint32_t edgeId = adjacency[arc];
                        if (edges[edgeId].residual == FlowType(0)) {
                            continue;
                        }
                        uint32_t v = edges[edgeId].to;
                        CostType nextDist = distU + edges[edgeId].cost;
                        if (nextDist < potentials[v]) {
                            potentials[v] = nextDist;
                            if (!inQueue[v]) {
                                spfaQueue[tail] = v;
                                tail = (tail + 1 == nodeCountValue) ? 0 : tail + 1;
                                ++queueSize;
                                inQueue[v] = 1;
                            }
                        }
                    }
                }

                for (size_t u = 0; u < nodeCountValue; ++u) {
                    if (potentials[u] == inf) {
                        potentials[u] = CostType(0);
                    }
                }

                potentialsInitialized = true;
                potentialSource = source;
            }

            bool findShortestPath(size_t source, size_t sink) {
                constexpr CostType inf = std::numeric_limits<CostType>::max();
                distances.assign(nodeCountValue, inf);
                visited.assign(nodeCountValue, 0);
                parentEdge.resize(nodeCountValue);
                heap.clear();

                uint32_t sourceNode = static_cast<uint32_t>(source);
                uint32_t sinkNode = static_cast<uint32_t>(sink);

                distances[sourceNode] = CostType(0);
                heap.push({CostType(0), sourceNode});

                while (!heap.empty()) {
                    std::pair<CostType, uint32_t> top = heap.popMin();
                    CostType distU = top.first;
                    uint32_t u = top.second;
                    if (visited[u]) {
                        continue;
                    }
                    visited[u] = 1;
                    if (u == sinkNode) {
                        break;
                    }

                    CostType potU = potentials[u];
                    uint32_t endArc = offsets[u + 1];
                    for (uint32_t arc = offsets[u]; arc < endArc; ++arc) {
                        uint32_t edgeId = adjacency[arc];
                        if (edges[edgeId].residual == FlowType(0)) {
                            continue;
                        }
                        uint32_t v = edges[edgeId].to;
                        if (visited[v]) {
                            continue;
                        }
                        CostType reducedCost = edges[edgeId].cost + potU - potentials[v];
                        MAISTRIE_ASSERT(reducedCost >= CostType(0));
                        CostType nextDist = distU + reducedCost;
                        if (nextDist < distances[v]) {
                            distances[v] = nextDist;
                            parentEdge[v] = edgeId;
                            heap.push({nextDist, v});
                        }
                    }
                }

                if (!visited[sinkNode]) {
                    return false;
                }

                CostType distSink = distances[sinkNode];
                for (size_t v = 0; v < nodeCountValue; ++v) {
                    if (visited[v]) {
                        potentials[v] -= distSink - distances[v];
                    }
                }
                return true;
            }

          public:
            class EdgeInfo {
              public:
                size_t from;
                size_t to;
                FlowType capacity;
                FlowType flow;
                CostType cost;
            };

            explicit MinCostMaxFlow(size_t vertices = 0) : nodeCountValue(vertices) {}

            size_t addEdge(size_t from, size_t to, FlowType capacity, CostType cost) {
                MAISTRIE_ASSERT(!hasSolved);
                MAISTRIE_ASSERT(from < nodeCountValue);
                MAISTRIE_ASSERT(to < nodeCountValue);
                if constexpr (std::is_signed_v<FlowType>) {
                    MAISTRIE_ASSERT(capacity >= FlowType(0));
                }

                size_t index = edgeCapacity.size();
                edges.pushBack(InternalEdge{static_cast<uint32_t>(to), capacity, cost});
                edges.pushBack(InternalEdge{static_cast<uint32_t>(from), FlowType(0), -cost});
                edgeCapacity.pushBack(capacity);

                if (cost < CostType(0) && capacity > FlowType(0)) {
                    hasNegativeCost = true;
                }
                isDirty = true;
                return index;
            }

            core::FastVector<std::pair<FlowType, CostType>>
            slope(size_t source,                                               //
                  size_t sink,                                                 //
                  FlowType flowLimit = std::numeric_limits<FlowType>::max()) { //
                MAISTRIE_ASSERT(source < nodeCountValue);
                MAISTRIE_ASSERT(sink < nodeCountValue);
                if constexpr (std::is_signed_v<FlowType>) {
                    MAISTRIE_ASSERT(flowLimit >= FlowType(0));
                }

                core::FastVector<std::pair<FlowType, CostType>> result;
                FlowType flow = FlowType(0);
                CostType cost = CostType(0);
                result.pushBack({flow, cost});

                if (source == sink || flowLimit == FlowType(0)) {
                    return result;
                }

                ensureCsr();
                if (!potentialsInitialized || (hasNegativeCost && source != potentialSource)) {
                    initializePotentials(source);
                }
                hasSolved = true;

                CostType prevCostPerFlow = CostType(0);
                bool hasSegment = false;
                uint32_t sourceNode = static_cast<uint32_t>(source);
                uint32_t sinkNode = static_cast<uint32_t>(sink);

                while (flow < flowLimit && findShortestPath(source, sink)) {
                    FlowType augment = flowLimit - flow;
                    for (uint32_t v = sinkNode; v != sourceNode; v = edges[parentEdge[v] ^ 1].to) {
                        FlowType res = edges[parentEdge[v]].residual;
                        if (res < augment) {
                            augment = res;
                        }
                    }

                    for (uint32_t v = sinkNode; v != sourceNode; v = edges[parentEdge[v] ^ 1].to) {
                        uint32_t edgeId = parentEdge[v];
                        edges[edgeId].residual -= augment;
                        edges[edgeId ^ 1].residual += augment;
                    }

                    CostType unitCost = potentials[sinkNode] - potentials[sourceNode];
                    flow += augment;
                    cost += static_cast<CostType>(augment) * unitCost;

                    if (hasSegment && unitCost == prevCostPerFlow) {
                        result.popBack();
                    }
                    result.pushBack({flow, cost});
                    prevCostPerFlow = unitCost;
                    hasSegment = true;
                }

                return result;
            }

            std::pair<FlowType, CostType>
            minCostMaxFlow(size_t source,                                               //
                           size_t sink,                                                 //
                           FlowType flowLimit = std::numeric_limits<FlowType>::max()) { //
                return slope(source, sink, flowLimit).back();
            }

            [[nodiscard]] EdgeInfo getEdge(size_t edgeIndex) const {
                MAISTRIE_ASSERT(edgeIndex < edgeCapacity.size());
                size_t idx = edgeIndex * 2;
                return EdgeInfo{static_cast<size_t>(edges[idx + 1].to),
                                static_cast<size_t>(edges[idx].to), edgeCapacity[edgeIndex],
                                edgeCapacity[edgeIndex] - edges[idx].residual, edges[idx].cost};
            }

            [[nodiscard]] size_t edgeCount() const noexcept {
                return edgeCapacity.size();
            }

            [[nodiscard]] size_t size() const noexcept {
                return nodeCountValue;
            }

            void clearFlow() {
                size_t count = edgeCapacity.size();
                hasNegativeCost = false;
                for (size_t i = 0; i < count; ++i) {
                    edges[2 * i].residual = edgeCapacity[i];
                    edges[2 * i + 1].residual = FlowType(0);
                    if (edges[2 * i].cost < CostType(0) && edgeCapacity[i] > FlowType(0)) {
                        hasNegativeCost = true;
                    }
                }
                potentialsInitialized = false;
                hasSolved = false;
                potentialSource = invalidSource;
            }
        };

    } // namespace search
} // namespace maistrie

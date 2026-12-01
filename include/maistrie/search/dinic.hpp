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

        template <typename FlowType = long long> class Dinic {
          private:
            class InternalEdge {
              public:
                uint32_t to;
                FlowType residual;
            };

            class DfsFrame {
              public:
                uint32_t node;
                uint32_t incomingEdge;
                FlowType pushed;
                FlowType totalPushed;
            };

            size_t nodeCountValue = 0;
            bool isDirty = false;
            core::FastVector<InternalEdge> edges;
            core::FastVector<FlowType> edgeCapacity;
            core::FastVector<FlowType> edgeReverseCapacity;
            core::FastVector<uint32_t> offsets;
            core::FastVector<uint32_t> adjacency;
            core::FastVector<uint32_t> writeCursor;
            core::FastVector<uint32_t> currentArc;
            core::FastVector<int32_t> levels;
            core::FastVector<uint32_t> bfsQueue;
            core::FastVector<DfsFrame> dfsStack;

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

            bool bfs(size_t source, size_t sink) {
                levels.assign(nodeCountValue, -1);
                bfsQueue.clear();
                levels[source] = 0;
                bfsQueue.pushBack(static_cast<uint32_t>(source));

                size_t head = 0;
                uint32_t sinkNode = static_cast<uint32_t>(sink);
                while (head < bfsQueue.size()) {
                    uint32_t u = bfsQueue[head++];
                    if (u == sinkNode) {
                        return true;
                    }
                    int32_t nextLevel = levels[u] + 1;
                    uint32_t endArc = offsets[u + 1];
                    for (uint32_t arc = offsets[u]; arc < endArc; ++arc) {
                        uint32_t edgeId = adjacency[arc];
                        if (edges[edgeId].residual == FlowType(0)) {
                            continue;
                        }
                        uint32_t v = edges[edgeId].to;
                        if (levels[v] == -1) {
                            levels[v] = nextLevel;
                            bfsQueue.pushBack(v);
                        }
                    }
                }

                return levels[sink] >= 0;
            }

            FlowType dfs(size_t source, size_t sink, FlowType limit) {
                uint32_t sinkNode = static_cast<uint32_t>(sink);
                FlowType pushedTotal = FlowType(0);

                dfsStack.clear();
                dfsStack.pushBack(DfsFrame{static_cast<uint32_t>(source), 0u, limit, FlowType(0)});

                while (!dfsStack.empty()) {
                    DfsFrame& top = dfsStack.back();
                    uint32_t u = top.node;

                    if (top.totalPushed == top.pushed) {
                        FlowType pushedOut = top.totalPushed;
                        uint32_t edgeId = top.incomingEdge;
                        dfsStack.popBack();
                        if (dfsStack.empty()) {
                            pushedTotal += pushedOut;
                            break;
                        }
                        DfsFrame& parent = dfsStack.back();
                        edges[edgeId].residual -= pushedOut;
                        edges[edgeId ^ 1].residual += pushedOut;
                        parent.totalPushed += pushedOut;
                        if (parent.totalPushed < parent.pushed ||
                            edges[edgeId].residual == FlowType(0)) {
                            ++currentArc[parent.node];
                        }
                        continue;
                    }

                    uint32_t& arc = currentArc[u];
                    uint32_t endArc = offsets[u + 1];
                    bool pushedChild = false;

                    while (arc < endArc) {
                        uint32_t edgeId = adjacency[arc];
                        uint32_t v = edges[edgeId].to;
                        FlowType res = edges[edgeId].residual;
                        if (res == FlowType(0) || levels[v] != levels[u] + 1) {
                            ++arc;
                            continue;
                        }

                        FlowType childPush = std::min(top.pushed - top.totalPushed, res);
                        if (v == sinkNode) {
                            edges[edgeId].residual -= childPush;
                            edges[edgeId ^ 1].residual += childPush;
                            top.totalPushed += childPush;
                            if (edges[edgeId].residual == FlowType(0)) {
                                ++arc;
                            }
                            if (top.totalPushed == top.pushed) {
                                break;
                            }
                        } else {
                            dfsStack.pushBack(DfsFrame{v, edgeId, childPush, FlowType(0)});
                            pushedChild = true;
                            break;
                        }
                    }

                    if (pushedChild) {
                        continue;
                    }

                    if (top.totalPushed < top.pushed) {
                        levels[u] = -1;
                        FlowType pushedOut = top.totalPushed;
                        uint32_t edgeId = top.incomingEdge;
                        dfsStack.popBack();
                        if (dfsStack.empty()) {
                            pushedTotal += pushedOut;
                            break;
                        }
                        DfsFrame& parent = dfsStack.back();
                        edges[edgeId].residual -= pushedOut;
                        edges[edgeId ^ 1].residual += pushedOut;
                        parent.totalPushed += pushedOut;
                        ++currentArc[parent.node];
                    }
                }

                return pushedTotal;
            }

          public:
            class EdgeInfo {
              public:
                size_t from;
                size_t to;
                FlowType capacity;
                FlowType flow;
            };

            explicit Dinic(size_t vertices = 0) : nodeCountValue(vertices) {}

            size_t addEdge(size_t from,                              //
                           size_t to,                                //
                           FlowType capacity,                        //
                           FlowType reverseCapacity = FlowType(0)) { //
                MAISTRIE_ASSERT(from < nodeCountValue);
                MAISTRIE_ASSERT(to < nodeCountValue);
                if constexpr (std::is_signed_v<FlowType>) {
                    MAISTRIE_ASSERT(capacity >= FlowType(0));
                    MAISTRIE_ASSERT(reverseCapacity >= FlowType(0));
                }

                size_t index = edgeCapacity.size();
                edges.pushBack(InternalEdge{static_cast<uint32_t>(to), capacity});
                edges.pushBack(InternalEdge{static_cast<uint32_t>(from), reverseCapacity});
                edgeCapacity.pushBack(capacity);
                edgeReverseCapacity.pushBack(reverseCapacity);
                isDirty = true;
                return index;
            }

            FlowType maxFlow(size_t source,                                               //
                             size_t sink,                                                 //
                             FlowType flowLimit = std::numeric_limits<FlowType>::max()) { //
                MAISTRIE_ASSERT(source < nodeCountValue);
                MAISTRIE_ASSERT(sink < nodeCountValue);
                if constexpr (std::is_signed_v<FlowType>) {
                    MAISTRIE_ASSERT(flowLimit >= FlowType(0));
                }

                if (source == sink || flowLimit == FlowType(0)) {
                    return FlowType(0);
                }

                ensureCsr();
                currentArc.resize(nodeCountValue);

                FlowType totalFlow = FlowType(0);
                while (totalFlow < flowLimit && bfs(source, sink)) {
                    if (nodeCountValue > 0) {
                        std::copy_n(offsets.data(), nodeCountValue, currentArc.data());
                    }
                    totalFlow += dfs(source, sink, flowLimit - totalFlow);
                }
                return totalFlow;
            }

            [[nodiscard]] core::FastVector<uint8_t> minCut(size_t source) {
                MAISTRIE_ASSERT(source < nodeCountValue);
                ensureCsr();

                core::FastVector<uint8_t> visited(nodeCountValue, 0);
                bfsQueue.clear();
                visited[source] = 1;
                bfsQueue.pushBack(static_cast<uint32_t>(source));

                size_t head = 0;
                while (head < bfsQueue.size()) {
                    uint32_t u = bfsQueue[head++];
                    uint32_t endArc = offsets[u + 1];
                    for (uint32_t arc = offsets[u]; arc < endArc; ++arc) {
                        uint32_t edgeId = adjacency[arc];
                        if (edges[edgeId].residual == FlowType(0)) {
                            continue;
                        }
                        uint32_t v = edges[edgeId].to;
                        if (!visited[v]) {
                            visited[v] = 1;
                            bfsQueue.pushBack(v);
                        }
                    }
                }

                return visited;
            }

            [[nodiscard]] EdgeInfo getEdge(size_t edgeIndex) const {
                MAISTRIE_ASSERT(edgeIndex < edgeCapacity.size());
                size_t idx = edgeIndex * 2;
                return EdgeInfo{static_cast<size_t>(edges[idx + 1].to),
                                static_cast<size_t>(edges[idx].to), edgeCapacity[edgeIndex],
                                edgeCapacity[edgeIndex] - edges[idx].residual};
            }

            [[nodiscard]] size_t edgeCount() const noexcept {
                return edgeCapacity.size();
            }

            [[nodiscard]] size_t size() const noexcept {
                return nodeCountValue;
            }

            void clearFlow() {
                size_t count = edgeCapacity.size();
                for (size_t i = 0; i < count; ++i) {
                    edges[2 * i].residual = edgeCapacity[i];
                    edges[2 * i + 1].residual = edgeReverseCapacity[i];
                }
            }
        };

    } // namespace search
} // namespace maistrie

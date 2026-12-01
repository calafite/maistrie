#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "edgeEndpoint.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <utility>

namespace maistrie {
    namespace search {
        class StronglyConnectedComponents {
          public:
            size_t componentCount;
            core::FastVector<size_t> componentId;
            core::FastVector<core::FastVector<size_t>> components;

            template <typename GraphType>
            explicit StronglyConnectedComponents(const GraphType& adjacencyList) {
                size_t nodeCount = adjacencyList.size();
                componentId.assign(nodeCount, static_cast<size_t>(-1));
                componentCount = 0;

                entryTimes.assign(nodeCount, 0);
                lowLinks.assign(nodeCount, 0);
                onStack.assign(nodeCount, 0);
                nodeStack.reserve(nodeCount);
                timer = 1;

                using EdgeIterator =
                    decltype(std::begin(std::declval<const GraphType&>()[size_t(0)]));
                core::FastVector<StackFrame<EdgeIterator>> dfsStack;

                for (size_t index = 0; index < nodeCount; ++index) {
                    if (entryTimes[index] == 0) {
                        performTarjan(index, adjacencyList, dfsStack);
                    }
                }

                entryTimes.clear();
                lowLinks.clear();
                onStack.clear();
                nodeStack.clear();
            }

            template <typename GraphType>
            [[nodiscard]] core::FastVector<core::FastVector<size_t>>
            buildCondensationGraph(const GraphType& adjacencyList) const {

                core::FastVector<core::FastVector<size_t>> dag(componentCount);
                size_t nodeCount = adjacencyList.size();

                for (size_t u = 0; u < nodeCount; ++u) {
                    size_t uComponent = componentId[u];
                    for (const auto& edge : adjacencyList[u]) {
                        size_t v = getEndpoint(edge);
                        size_t vComponent = componentId[v];
                        if (uComponent != vComponent) {
                            dag[uComponent].pushBack(vComponent);
                        }
                    }
                }

                for (size_t i = 0; i < componentCount; ++i) {
                    dag[i].sort();
                    dag[i].unique();
                }

                return dag;
            }

          private:
            template <typename EdgeIterator> class StackFrame {
              public:
                size_t node;
                EdgeIterator current;
                EdgeIterator end;
            };

            core::FastVector<size_t> entryTimes;
            core::FastVector<size_t> lowLinks;
            core::FastVector<uint8_t> onStack;
            core::FastVector<size_t> nodeStack;
            size_t timer;

            template <typename GraphType, typename EdgeIterator>
            void performTarjan(size_t start, const GraphType& adjacencyList,
                               core::FastVector<StackFrame<EdgeIterator>>& dfsStack) {
                entryTimes[start] = lowLinks[start] = timer++;
                nodeStack.pushBack(start);
                onStack[start] = 1;
                auto&& startAdj = adjacencyList[start];
                dfsStack.pushBack(
                    StackFrame<EdgeIterator>{start, std::begin(startAdj), std::end(startAdj)});

                while (!dfsStack.empty()) {
                    StackFrame<EdgeIterator>& top = dfsStack.back();
                    if (top.current == top.end) {
                        size_t current = top.node;
                        if (lowLinks[current] == entryTimes[current]) {
                            core::FastVector<size_t> currentComponent;
                            size_t node;
                            do {
                                node = nodeStack.back();
                                nodeStack.popBack();
                                onStack[node] = 0;
                                componentId[node] = componentCount;
                                currentComponent.pushBack(node);
                            } while (current != node);

                            components.pushBack(std::move(currentComponent));
                            componentCount++;
                        }
                        dfsStack.popBack();
                        if (!dfsStack.empty()) {
                            size_t parentNode = dfsStack.back().node;
                            lowLinks[parentNode] =
                                std::min(lowLinks[parentNode], lowLinks[current]);
                        }
                        continue;
                    }

                    size_t current = top.node;
                    size_t neighbor = getEndpoint(*top.current);
                    ++top.current;

                    if (entryTimes[neighbor] == 0) {
                        entryTimes[neighbor] = lowLinks[neighbor] = timer++;
                        nodeStack.pushBack(neighbor);
                        onStack[neighbor] = 1;
                        auto&& neighborAdj = adjacencyList[neighbor];
                        dfsStack.pushBack(StackFrame<EdgeIterator>{
                            neighbor, std::begin(neighborAdj), std::end(neighborAdj)});
                    } else if (onStack[neighbor] == 1) {
                        lowLinks[current] = std::min(lowLinks[current], entryTimes[neighbor]);
                    }
                }
            }
        };
    } // namespace search
} // namespace maistrie

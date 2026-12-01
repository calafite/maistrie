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
        class BridgeDecomposition {
          private:
            static constexpr size_t unvisited = static_cast<size_t>(-1);

            template <typename EdgeIterator> class StackFrame {
              public:
                size_t node;
                size_t parent;
                EdgeIterator current;
                EdgeIterator end;
                bool skippedParent;
                size_t rootChildren;
            };

            template <typename GraphType, typename EdgeIterator>
            void
            performLowLink(size_t start, const GraphType& adjacencyList,
                           core::FastVector<size_t>& entryTimes, core::FastVector<size_t>& lowLinks,
                           core::FastVector<size_t>& edgeStack,
                           core::FastVector<StackFrame<EdgeIterator>>& dfsStack, size_t& timer) {
                entryTimes[start] = lowLinks[start] = timer++;
                edgeStack.pushBack(start);

                auto&& startAdj = adjacencyList[start];
                dfsStack.pushBack(StackFrame<EdgeIterator>{start, unvisited, std::begin(startAdj),
                                                           std::end(startAdj), false, 0});

                while (!dfsStack.empty()) {
                    StackFrame<EdgeIterator>& top = dfsStack.back();
                    if (top.current == top.end) {
                        size_t finishedNode = top.node;
                        size_t parentNode = top.parent;
                        size_t rootChildren = top.rootChildren;

                        if (parentNode == unvisited && rootChildren >= 2) {
                            isArticulationPoint[finishedNode] = 1;
                        }

                        if (lowLinks[finishedNode] == entryTimes[finishedNode]) {
                            core::FastVector<size_t> currentComponent;
                            size_t poppedNode;
                            do {
                                poppedNode = edgeStack.back();
                                edgeStack.popBack();
                                componentId[poppedNode] = componentCount;
                                currentComponent.pushBack(poppedNode);
                            } while (poppedNode != finishedNode);

                            components.pushBack(std::move(currentComponent));
                            ++componentCount;

                            if (parentNode != unvisited) {
                                bridges.pushBack({parentNode, finishedNode});
                            }
                        }

                        dfsStack.popBack();
                        if (!dfsStack.empty()) {
                            StackFrame<EdgeIterator>& parentFrame = dfsStack.back();
                            lowLinks[parentFrame.node] =
                                std::min(lowLinks[parentFrame.node], lowLinks[finishedNode]);
                            if (parentFrame.parent != unvisited &&
                                lowLinks[finishedNode] >= entryTimes[parentFrame.node]) {
                                isArticulationPoint[parentFrame.node] = 1;
                            }
                        }
                        continue;
                    }

                    size_t currentNode = top.node;
                    size_t neighbor = getEndpoint(*top.current);
                    ++top.current;

                    if (neighbor == currentNode) {
                        continue;
                    }
                    if (neighbor == top.parent && !top.skippedParent) {
                        top.skippedParent = true;
                        continue;
                    }

                    if (entryTimes[neighbor] == 0) {
                        if (top.parent == unvisited) {
                            ++top.rootChildren;
                        }
                        entryTimes[neighbor] = lowLinks[neighbor] = timer++;
                        edgeStack.pushBack(neighbor);

                        auto&& neighborAdj = adjacencyList[neighbor];
                        dfsStack.pushBack(
                            StackFrame<EdgeIterator>{neighbor, currentNode, std::begin(neighborAdj),
                                                     std::end(neighborAdj), false, 0});
                    } else {
                        lowLinks[currentNode] =
                            std::min(lowLinks[currentNode], entryTimes[neighbor]);
                    }
                }
            }

          public:
            size_t componentCount;
            core::FastVector<size_t> componentId;
            core::FastVector<core::FastVector<size_t>> components;
            core::FastVector<std::pair<size_t, size_t>> bridges;
            core::FastVector<size_t> articulationPoints;
            core::FastVector<uint8_t> isArticulationPoint;

            BridgeDecomposition() : componentCount(0) {}

            template <typename GraphType>
            explicit BridgeDecomposition(const GraphType& adjacencyList) : componentCount(0) {
                size_t nodeCount = adjacencyList.size();
                componentId.assign(nodeCount, unvisited);
                isArticulationPoint.assign(nodeCount, 0);

                core::FastVector<size_t> entryTimes(nodeCount, 0);
                core::FastVector<size_t> lowLinks(nodeCount, 0);
                core::FastVector<size_t> edgeStack;
                edgeStack.reserve(nodeCount);

                using EdgeIterator =
                    decltype(std::begin(std::declval<const GraphType&>()[size_t(0)]));
                core::FastVector<StackFrame<EdgeIterator>> dfsStack;
                size_t timer = 1;

                for (size_t index = 0; index < nodeCount; ++index) {
                    if (entryTimes[index] == 0) {
                        performLowLink(index, adjacencyList, entryTimes, lowLinks, edgeStack,
                                       dfsStack, timer);
                    }
                }

                for (size_t index = 0; index < nodeCount; ++index) {
                    if (isArticulationPoint[index] != 0) {
                        articulationPoints.pushBack(index);
                    }
                }
            }

            [[nodiscard]] core::FastVector<core::FastVector<size_t>> buildBridgeTree() const {
                core::FastVector<core::FastVector<size_t>> tree(componentCount);
                for (const auto& bridge : bridges) {
                    size_t firstComp = componentId[bridge.first];
                    size_t secondComp = componentId[bridge.second];
                    tree[firstComp].pushBack(secondComp);
                    tree[secondComp].pushBack(firstComp);
                }
                return tree;
            }
        };
    } // namespace search
} // namespace maistrie

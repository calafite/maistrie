#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "edgeEndpoint.hpp"
#include <cstddef>
#include <iterator>
#include <utility>

namespace maistrie {
    namespace search {
        template <typename GraphType> class TreeDepthFirstSearch {
          private:
            template <typename EdgeIterator> class StackFrame {
              public:
                size_t node;
                EdgeIterator current;
                EdgeIterator end;
            };

            void performDepthFirstSearch( //
                size_t root,              //
                const GraphType& adjacencyList) {
                using EdgeIterator =
                    decltype(std::begin(std::declval<const GraphType&>()[size_t(0)]));
                core::FastVector<StackFrame<EdgeIterator>> stack;

                parents[root] = unvisited;
                entryTimes[root] = timer++;
                auto&& rootAdj = adjacencyList[root];
                stack.pushBack(
                    StackFrame<EdgeIterator>{root, std::begin(rootAdj), std::end(rootAdj)});

                while (!stack.empty()) {
                    StackFrame<EdgeIterator>& top = stack.back();
                    if (top.current == top.end) {
                        size_t finishedNode = top.node;
                        exitTimes[finishedNode] = timer;
                        stack.popBack();
                        if (!stack.empty()) {
                            subtreeSizes[stack.back().node] += subtreeSizes[finishedNode];
                        }
                        continue;
                    }

                    size_t currentNode = top.node;
                    size_t neighbor = getEndpoint(*top.current);
                    ++top.current;

                    if (neighbor != parents[currentNode]) {
                        depths[neighbor] = depths[currentNode] + 1;
                        parents[neighbor] = currentNode;
                        entryTimes[neighbor] = timer++;
                        auto&& neighborAdj = adjacencyList[neighbor];
                        stack.pushBack(StackFrame<EdgeIterator>{neighbor, std::begin(neighborAdj),
                                                                std::end(neighborAdj)});
                    }
                }
            }

          public:
            static constexpr size_t unvisited = static_cast<size_t>(-1);

            core::FastVector<size_t> parents;
            core::FastVector<size_t> depths;
            core::FastVector<size_t> subtreeSizes;
            core::FastVector<size_t> entryTimes;
            core::FastVector<size_t> exitTimes;
            size_t timer;

            TreeDepthFirstSearch(size_t root, const GraphType& adjacencyList) {
                size_t nodeCount = adjacencyList.size();
                MAISTRIE_ASSERT(root < nodeCount);

                parents.assign(nodeCount, unvisited);
                depths.assign(nodeCount, 0);
                subtreeSizes.assign(nodeCount, 1);
                entryTimes.assign(nodeCount, unvisited);
                exitTimes.assign(nodeCount, unvisited);
                timer = 0;

                performDepthFirstSearch(root, adjacencyList);
            }

            bool isAncestor(size_t first, size_t second) const {
                MAISTRIE_ASSERT(first < entryTimes.size());
                MAISTRIE_ASSERT(second < entryTimes.size());
                return entryTimes[first] <= entryTimes[second] &&
                    entryTimes[second] < exitTimes[first];
            }
        };
    } // namespace search
} // namespace maistrie

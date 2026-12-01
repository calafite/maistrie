#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "edgeEndpoint.hpp"
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <utility>

namespace maistrie {
    namespace search {

        template <typename GraphType> class GraphDepthFirstSearch {
          private:
            template <typename EdgeIterator> class StackFrame {
              public:
                size_t node;
                EdgeIterator current;
                EdgeIterator end;
            };

            void initialize(size_t nodeCount, bool recordPaths) {
                states.assign(nodeCount, 0);
                entryTimes.assign(nodeCount, unvisited);
                exitTimes.assign(nodeCount, unvisited);
                if (recordPaths) {
                    parents.assign(nodeCount, unvisited);
                }
                timer = 0;
                hasCycle = false;
            }

            void performDepthFirstSearch( //
                size_t start,             //
                const GraphType& adjacencyList,
                bool recordPaths //
            ) {
                using EdgeIterator =
                    decltype(std::begin(std::declval<const GraphType&>()[size_t(0)]));
                core::FastVector<StackFrame<EdgeIterator>> stack;

                states[start] = 1;
                entryTimes[start] = timer++;
                if (recordPaths) {
                    parents[start] = unvisited;
                }
                auto&& startAdj = adjacencyList[start];
                stack.pushBack(
                    StackFrame<EdgeIterator>{start, std::begin(startAdj), std::end(startAdj)});

                while (!stack.empty()) {
                    StackFrame<EdgeIterator>& top = stack.back();
                    if (top.current == top.end) {
                        states[top.node] = 2;
                        exitTimes[top.node] = timer;
                        stack.popBack();
                        continue;
                    }

                    size_t currentNode = top.node;
                    size_t neighbor = getEndpoint(*top.current);
                    ++top.current;

                    if (states[neighbor] == 0) {
                        states[neighbor] = 1;
                        entryTimes[neighbor] = timer++;
                        if (recordPaths) {
                            parents[neighbor] = currentNode;
                        }
                        auto&& neighborAdj = adjacencyList[neighbor];
                        stack.pushBack(StackFrame<EdgeIterator>{neighbor, std::begin(neighborAdj),
                                                                std::end(neighborAdj)});
                    } else if (states[neighbor] == 1) {
                        hasCycle = true;
                    }
                }
            }

          public:
            static constexpr size_t unvisited = static_cast<size_t>(-1);

            core::FastVector<size_t> parents;
            core::FastVector<size_t> entryTimes;
            core::FastVector<size_t> exitTimes;
            core::FastVector<uint8_t> states;
            size_t timer;
            bool hasCycle;

            GraphDepthFirstSearch(size_t start, //
                                  const GraphType& adjacencyList,
                                  bool recordPaths = false //
            ) {
                size_t nodeCount = adjacencyList.size();
                MAISTRIE_ASSERT(start < nodeCount);
                initialize(nodeCount, recordPaths);
                performDepthFirstSearch(start, adjacencyList, recordPaths);
            }

            GraphDepthFirstSearch(const core::FastVector<size_t>& starts,
                                  const GraphType& adjacencyList, bool recordPaths = false) {
                size_t nodeCount = adjacencyList.size();
                initialize(nodeCount, recordPaths);

                for (size_t start : starts) {
                    MAISTRIE_ASSERT(start < nodeCount);
                    if (states[start] == 0) {
                        performDepthFirstSearch(start, adjacencyList, recordPaths);
                    }
                }
            }

            core::FastVector<size_t> getPath(size_t target) const {
                MAISTRIE_ASSERT(
                    !parents.empty() &&
                    "Paths were not tracked. Initialize the GraphDepthFirstSearch class with "
                    "recordPaths = true.");
                MAISTRIE_ASSERT(target < states.size());

                if (states[target] == 0) {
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

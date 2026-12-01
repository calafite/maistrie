#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace maistrie {
    namespace ds {

        template <typename CoordType = long long, typename ValueType = long long,
                  bool Minimize = true>
        class LiChaoTree {
          private:
            static constexpr uint32_t NULL_NODE = static_cast<uint32_t>(-1);

            class Line {
              public:
                ValueType slope;
                ValueType intercept;

                [[nodiscard]] ValueType evaluate(CoordType x) const noexcept {
                    return slope * static_cast<ValueType>(x) + intercept;
                }
            };

            class Node {
              public:
                Line line{};
                uint32_t leftChild = NULL_NODE;
                uint32_t rightChild = NULL_NODE;
                bool hasLine = false;
            };

            class SegmentTask {
              public:
                uint32_t nodeIndex;
                CoordType left;
                CoordType right;
            };

            CoordType minCoordValue;
            CoordType maxCoordValue;
            core::FastVector<Node> nodes;

            [[nodiscard]] static constexpr CoordType midpoint(CoordType left,
                                                              CoordType right) noexcept {
                using UnsignedCoord = std::make_unsigned_t<CoordType>;
                UnsignedCoord span =
                    static_cast<UnsignedCoord>(right) - static_cast<UnsignedCoord>(left);
                return static_cast<CoordType>(static_cast<UnsignedCoord>(left) + (span >> 1));
            }

            [[nodiscard]] static constexpr bool isBetter(ValueType candidate,
                                                         ValueType current) noexcept {
                if constexpr (Minimize) {
                    return candidate < current;
                } else {
                    return candidate > current;
                }
            }

            [[nodiscard]] static constexpr ValueType identityValue() noexcept {
                if constexpr (Minimize) {
                    return std::numeric_limits<ValueType>::max();
                } else {
                    return std::numeric_limits<ValueType>::lowest();
                }
            }

            void insertAt(uint32_t nodeIndex, CoordType left, CoordType right, Line newLine) {
                while (true) {
                    if (!nodes[nodeIndex].hasLine) {
                        nodes[nodeIndex].line = newLine;
                        nodes[nodeIndex].hasLine = true;
                        return;
                    }

                    Line currentLine = nodes[nodeIndex].line;
                    CoordType mid = midpoint(left, right);

                    bool betterLeft = isBetter(newLine.evaluate(left), currentLine.evaluate(left));
                    bool betterMid = isBetter(newLine.evaluate(mid), currentLine.evaluate(mid));

                    if (betterMid) {
                        nodes[nodeIndex].line = newLine;
                        newLine = currentLine;
                    }

                    if (left == right) {
                        return;
                    }

                    if (betterLeft != betterMid) {
                        if (nodes[nodeIndex].leftChild == NULL_NODE) {
                            uint32_t childIndex = static_cast<uint32_t>(nodes.size());
                            nodes.emplaceBack();
                            nodes[nodeIndex].leftChild = childIndex;
                        }
                        nodeIndex = nodes[nodeIndex].leftChild;
                        right = mid;
                    } else {
                        bool betterRight = isBetter(newLine.evaluate(right),
                                                    nodes[nodeIndex].line.evaluate(right));
                        if (!betterRight) {
                            return;
                        }
                        if (nodes[nodeIndex].rightChild == NULL_NODE) {
                            uint32_t childIndex = static_cast<uint32_t>(nodes.size());
                            nodes.emplaceBack();
                            nodes[nodeIndex].rightChild = childIndex;
                        }
                        nodeIndex = nodes[nodeIndex].rightChild;
                        left = mid + 1;
                    }
                }
            }

          public:
            LiChaoTree(CoordType minCoord, CoordType maxCoord)
                : minCoordValue(minCoord), maxCoordValue(maxCoord) {
                MAISTRIE_ASSERT(minCoord <= maxCoord);
                nodes.emplaceBack();
            }

            void addLine(ValueType slope, ValueType intercept) {
                insertAt(0, minCoordValue, maxCoordValue, Line{slope, intercept});
            }

            void addSegment(ValueType slope, ValueType intercept, CoordType segmentLeft,
                            CoordType segmentRight) {
                if (segmentLeft < minCoordValue) {
                    segmentLeft = minCoordValue;
                }
                if (segmentRight > maxCoordValue) {
                    segmentRight = maxCoordValue;
                }
                if (segmentLeft > segmentRight) {
                    return;
                }

                Line newLine{slope, intercept};
                SegmentTask stack[sizeof(CoordType) * 8 + 4];
                size_t stackTop = 0;
                stack[stackTop++] = SegmentTask{0, minCoordValue, maxCoordValue};

                while (stackTop > 0) {
                    SegmentTask task = stack[--stackTop];
                    if (segmentLeft <= task.left && task.right <= segmentRight) {
                        insertAt(task.nodeIndex, task.left, task.right, newLine);
                        continue;
                    }

                    CoordType mid = midpoint(task.left, task.right);
                    if (segmentRight > mid) {
                        if (nodes[task.nodeIndex].rightChild == NULL_NODE) {
                            uint32_t childIndex = static_cast<uint32_t>(nodes.size());
                            nodes.emplaceBack();
                            nodes[task.nodeIndex].rightChild = childIndex;
                        }
                        stack[stackTop++] =
                            SegmentTask{nodes[task.nodeIndex].rightChild, mid + 1, task.right};
                    }
                    if (segmentLeft <= mid) {
                        if (nodes[task.nodeIndex].leftChild == NULL_NODE) {
                            uint32_t childIndex = static_cast<uint32_t>(nodes.size());
                            nodes.emplaceBack();
                            nodes[task.nodeIndex].leftChild = childIndex;
                        }
                        stack[stackTop++] =
                            SegmentTask{nodes[task.nodeIndex].leftChild, task.left, mid};
                    }
                }
            }

            [[nodiscard]] ValueType query(CoordType x) const noexcept {
                MAISTRIE_ASSERT(minCoordValue <= x && x <= maxCoordValue);
                ValueType result = identityValue();
                uint32_t nodeIndex = 0;
                CoordType left = minCoordValue;
                CoordType right = maxCoordValue;

                while (nodeIndex != NULL_NODE) {
                    const Node& node = nodes[nodeIndex];
                    if (node.hasLine) {
                        ValueType candidate = node.line.evaluate(x);
                        if (isBetter(candidate, result)) {
                            result = candidate;
                        }
                    }
                    if (left == right) {
                        break;
                    }
                    CoordType mid = midpoint(left, right);
                    if (x <= mid) {
                        nodeIndex = node.leftChild;
                        right = mid;
                    } else {
                        nodeIndex = node.rightChild;
                        left = mid + 1;
                    }
                }
                return result;
            }

            void clear() {
                nodes.clear();
                nodes.emplaceBack();
            }
        };

        template <typename CoordType = long long, typename ValueType = long long>
        using MinLiChaoTree = LiChaoTree<CoordType, ValueType, true>;

        template <typename CoordType = long long, typename ValueType = long long>
        using MaxLiChaoTree = LiChaoTree<CoordType, ValueType, false>;

    } // namespace ds
} // namespace maistrie

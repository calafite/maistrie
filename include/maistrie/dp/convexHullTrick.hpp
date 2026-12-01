#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace maistrie {
    namespace dp {

        template <typename ValueType = long long, bool Minimize = true>
        class MonotonicConvexHullTrick {
          private:
            class Line {
              public:
                ValueType slope;
                ValueType intercept;

                [[nodiscard]] ValueType evaluate(ValueType x) const noexcept {
                    return slope * x + intercept;
                }
            };

            core::FastVector<Line> hull;
            size_t headIndex = 0;
            size_t cursorIndex = 0;
            int slopeDirection = 0;
            int queryDirection = 0;
            ValueType lastQueryX = ValueType{};
            bool hasQueriedMonotonic = false;

            [[nodiscard]] static constexpr bool isBetter(ValueType candidate,
                                                         ValueType current) noexcept {
                if constexpr (Minimize) {
                    return candidate < current;
                } else {
                    return candidate > current;
                }
            }

            [[nodiscard]] bool isForwardAsXIncreases() const noexcept {
                if constexpr (Minimize) {
                    return slopeDirection < 0;
                } else {
                    return slopeDirection > 0;
                }
            }

            [[nodiscard]] bool isRedundant(const Line& first, const Line& middle,
                                           const Line& third) const noexcept {
                using WideType =
                    std::conditional_t<std::is_integral_v<ValueType>, __int128, long double>;
                WideType lhs = (static_cast<WideType>(third.intercept) -
                                static_cast<WideType>(middle.intercept)) *
                    (static_cast<WideType>(first.slope) - static_cast<WideType>(middle.slope));
                WideType rhs = (static_cast<WideType>(middle.intercept) -
                                static_cast<WideType>(first.intercept)) *
                    (static_cast<WideType>(middle.slope) - static_cast<WideType>(third.slope));
                return isForwardAsXIncreases() ? (lhs <= rhs) : (lhs >= rhs);
            }

          public:
            void addLine(ValueType slope, ValueType intercept) {
                if (hull.size() > headIndex) {
                    if (slope == hull.back().slope) {
                        if (!isBetter(intercept, hull.back().intercept)) {
                            return;
                        }
                        hull.popBack();
                    } else {
                        if (slopeDirection == 0) {
                            slopeDirection = (slope > hull.back().slope) ? 1 : -1;
                        } else {
                            MAISTRIE_ASSERT(slopeDirection > 0 ? slope > hull.back().slope
                                                               : slope < hull.back().slope);
                        }
                    }
                }

                Line newLine{slope, intercept};
                while (hull.size() - headIndex >= 2 &&
                       isRedundant(hull[hull.size() - 2], hull.back(), newLine)) {
                    hull.popBack();
                }
                hull.pushBack(newLine);
            }

            [[nodiscard]] ValueType query(ValueType x) const noexcept {
                MAISTRIE_ASSERT(!empty());
                size_t lo = headIndex;
                size_t hi = hull.size() - 1;
                while (lo < hi) {
                    size_t mid = lo + ((hi - lo) >> 1);
                    if (isBetter(hull[mid + 1].evaluate(x), hull[mid].evaluate(x))) {
                        lo = mid + 1;
                    } else {
                        hi = mid;
                    }
                }
                return hull[lo].evaluate(x);
            }

            [[nodiscard]] ValueType queryMonotonic(ValueType x) noexcept {
                MAISTRIE_ASSERT(!empty());
                if (!hasQueriedMonotonic) {
                    hasQueriedMonotonic = true;
                    lastQueryX = x;
                } else if (x != lastQueryX) {
                    int stepDirection = (x > lastQueryX) ? 1 : -1;
                    if (queryDirection == 0) {
                        queryDirection = stepDirection;
                    } else {
                        MAISTRIE_ASSERT(stepDirection == queryDirection);
                    }
                    lastQueryX = x;
                }

                if (queryDirection != 0 && slopeDirection != 0 &&
                    ((isForwardAsXIncreases() && queryDirection > 0) ||
                     (!isForwardAsXIncreases() && queryDirection < 0))) {
                    while (headIndex + 1 < hull.size() &&
                           isBetter(hull[headIndex + 1].evaluate(x), hull[headIndex].evaluate(x))) {
                        ++headIndex;
                    }
                    cursorIndex = headIndex;
                    return hull[headIndex].evaluate(x);
                }

                if (cursorIndex < headIndex) {
                    cursorIndex = headIndex;
                }
                if (cursorIndex >= hull.size()) {
                    cursorIndex = hull.size() - 1;
                }
                while (cursorIndex + 1 < hull.size() &&
                       isBetter(hull[cursorIndex + 1].evaluate(x), hull[cursorIndex].evaluate(x))) {
                    ++cursorIndex;
                }
                while (cursorIndex > headIndex &&
                       isBetter(hull[cursorIndex - 1].evaluate(x), hull[cursorIndex].evaluate(x))) {
                    --cursorIndex;
                }
                return hull[cursorIndex].evaluate(x);
            }

            [[nodiscard]] bool empty() const noexcept {
                return headIndex >= hull.size();
            }

            [[nodiscard]] size_t size() const noexcept {
                return hull.size() - headIndex;
            }

            void clear() noexcept {
                hull.clear();
                headIndex = 0;
                cursorIndex = 0;
                slopeDirection = 0;
                queryDirection = 0;
                lastQueryX = ValueType{};
                hasQueriedMonotonic = false;
            }
        };

        template <typename ValueType = long long>
        using MinConvexHullTrick = MonotonicConvexHullTrick<ValueType, true>;

        template <typename ValueType = long long>
        using MaxConvexHullTrick = MonotonicConvexHullTrick<ValueType, false>;

    } // namespace dp
} // namespace maistrie

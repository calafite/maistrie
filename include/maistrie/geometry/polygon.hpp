#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "point.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace maistrie {
    namespace geometry {

        enum class PolygonContainment : uint8_t { Outside = 0, Boundary = 1, Inside = 2 };

        template <typename Type>
        [[nodiscard]] inline bool onSegment(Point<Type> target, Point<Type> start,
                                            Point<Type> end) noexcept {
            if ((end - start).cross(target - start) != Type(0)) {
                return false;
            }
            return target.x >= std::min(start.x, end.x) && target.x <= std::max(start.x, end.x) &&
                target.y >= std::min(start.y, end.y) && target.y <= std::max(start.y, end.y);
        }

        template <typename Type>
        [[nodiscard]] inline bool segmentsIntersect(Point<Type> a1, Point<Type> a2, Point<Type> b1,
                                                    Point<Type> b2) noexcept {
            Type d1 = (a2 - a1).cross(b1 - a1);
            Type d2 = (a2 - a1).cross(b2 - a1);
            Type d3 = (b2 - b1).cross(a1 - b1);
            Type d4 = (b2 - b1).cross(a2 - b1);

            bool straddleA = (d1 > Type(0) && d2 < Type(0)) || (d1 < Type(0) && d2 > Type(0));
            bool straddleB = (d3 > Type(0) && d4 < Type(0)) || (d3 < Type(0) && d4 > Type(0));
            if (straddleA && straddleB) {
                return true;
            }
            if (d1 == Type(0) && onSegment(b1, a1, a2)) {
                return true;
            }
            if (d2 == Type(0) && onSegment(b2, a1, a2)) {
                return true;
            }
            if (d3 == Type(0) && onSegment(a1, b1, b2)) {
                return true;
            }
            if (d4 == Type(0) && onSegment(a2, b1, b2)) {
                return true;
            }
            return false;
        }

        template <typename Container>
        [[nodiscard]] inline auto signedTwiceArea(const Container& polygon) noexcept {
            using PointType = std::decay_t<decltype(polygon[0])>;
            using CoordType = decltype(PointType::x);
            size_t count = polygon.size();
            if (count < 3) {
                return CoordType(0);
            }
            CoordType total = CoordType(0);
            for (size_t index = 0; index < count; ++index) {
                size_t nextIndex = index + 1 == count ? 0 : index + 1;
                total += polygon[index].cross(polygon[nextIndex]);
            }
            return total;
        }

        template <typename Container>
        [[nodiscard]] inline double polygonArea(const Container& polygon) noexcept {
            return 0.5 * std::abs(static_cast<double>(signedTwiceArea(polygon)));
        }

        template <typename Container>
        [[nodiscard]] inline auto convexHull(const Container& inputPoints,
                                             bool includeCollinear = false) {
            using PointType = std::decay_t<decltype(inputPoints[0])>;
            using CoordType = decltype(PointType::x);

            core::FastVector<PointType> points;
            points.reserve(inputPoints.size());
            for (size_t index = 0; index < inputPoints.size(); ++index) {
                points.pushBack(inputPoints[index]);
            }
            if (points.empty()) {
                return points;
            }

            points.sort([](const PointType& left, const PointType& right) {
                if (left.x != right.x) {
                    return left.x < right.x;
                }
                return left.y < right.y;
            });
            points.unique();

            size_t count = points.size();
            if (count <= 2) {
                return points;
            }

            bool allCollinear = true;
            PointType baseDir = points.back() - points.front();
            for (size_t index = 1; index + 1 < count; ++index) {
                if (baseDir.cross(points[index] - points.front()) != CoordType(0)) {
                    allCollinear = false;
                    break;
                }
            }
            if (allCollinear) {
                if (includeCollinear) {
                    return points;
                }
                core::FastVector<PointType> endpoints;
                endpoints.pushBack(points.front());
                endpoints.pushBack(points.back());
                return endpoints;
            }

            core::FastVector<PointType> hull;
            hull.reserve(count + 1);

            for (size_t index = 0; index < count; ++index) {
                while (hull.size() >= 2) {
                    CoordType crossValue = (hull[hull.size() - 1] - hull[hull.size() - 2])
                                               .cross(points[index] - hull[hull.size() - 1]);
                    if (includeCollinear ? crossValue < CoordType(0) : crossValue <= CoordType(0)) {
                        hull.popBack();
                    } else {
                        break;
                    }
                }
                hull.pushBack(points[index]);
            }

            size_t lowerSize = hull.size();
            for (size_t index = count - 1; index > 0; --index) {
                const PointType& candidate = points[index - 1];
                while (hull.size() > lowerSize) {
                    CoordType crossValue = (hull[hull.size() - 1] - hull[hull.size() - 2])
                                               .cross(candidate - hull[hull.size() - 1]);
                    if (includeCollinear ? crossValue < CoordType(0) : crossValue <= CoordType(0)) {
                        hull.popBack();
                    } else {
                        break;
                    }
                }
                hull.pushBack(candidate);
            }

            hull.popBack();
            return hull;
        }

        template <typename Type>
        [[nodiscard]] inline PolygonContainment
        pointInConvexPolygon(const core::FastVector<Point<Type>>& hull,
                             Point<Type> target) noexcept {
            size_t count = hull.size();
            if (count == 0) {
                return PolygonContainment::Outside;
            }
            if (count == 1) {
                return target == hull[0] ? PolygonContainment::Boundary
                                         : PolygonContainment::Outside;
            }
            if (count == 2) {
                return onSegment(target, hull[0], hull[1]) ? PolygonContainment::Boundary
                                                           : PolygonContainment::Outside;
            }

            Point<Type> origin = hull[0];
            Point<Type> firstRay = hull[1] - origin;
            Point<Type> lastRay = hull[count - 1] - origin;
            Point<Type> queryVec = target - origin;

            Type firstCross = firstRay.cross(queryVec);
            Type lastCross = lastRay.cross(queryVec);

            if (firstCross < Type(0) || lastCross > Type(0)) {
                return PolygonContainment::Outside;
            }

            auto sameOrZeroDirection = [](Point<Type> reference, Point<Type> candidate) noexcept {
                if (candidate.x == Type(0) && candidate.y == Type(0)) {
                    return true;
                }
                return (reference.x > Type(0)) == (candidate.x > Type(0)) &&
                    (reference.x < Type(0)) == (candidate.x < Type(0)) &&
                    (reference.y > Type(0)) == (candidate.y > Type(0)) &&
                    (reference.y < Type(0)) == (candidate.y < Type(0));
            };

            if (firstCross == Type(0)) {
                size_t low = 1;
                size_t high = count - 1;
                while (low < high) {
                    size_t mid = low + (high - low + 1) / 2;
                    Point<Type> midVec = hull[mid] - origin;
                    if (firstRay.cross(midVec) == Type(0) &&
                        sameOrZeroDirection(firstRay, midVec)) {
                        low = mid;
                    } else {
                        high = mid - 1;
                    }
                }
                if (onSegment(target, origin, hull[low])) {
                    return PolygonContainment::Boundary;
                }
                if (lastCross != Type(0)) {
                    return PolygonContainment::Outside;
                }
            }

            if (lastCross == Type(0)) {
                size_t low = 1;
                size_t high = count - 1;
                while (low < high) {
                    size_t mid = low + (high - low) / 2;
                    Point<Type> midVec = hull[mid] - origin;
                    if (lastRay.cross(midVec) == Type(0) && sameOrZeroDirection(lastRay, midVec)) {
                        high = mid;
                    } else {
                        low = mid + 1;
                    }
                }
                return onSegment(target, origin, hull[low]) ? PolygonContainment::Boundary
                                                            : PolygonContainment::Outside;
            }

            size_t low = 1;
            size_t high = count - 1;
            while (low + 1 < high) {
                size_t mid = low + (high - low) / 2;
                if ((hull[mid] - origin).cross(queryVec) >= Type(0)) {
                    low = mid;
                } else {
                    high = mid;
                }
            }

            Type edgeCross = (hull[low + 1] - hull[low]).cross(target - hull[low]);
            if (edgeCross < Type(0)) {
                return PolygonContainment::Outside;
            }
            if (edgeCross == Type(0)) {
                return PolygonContainment::Boundary;
            }
            return PolygonContainment::Inside;
        }

        template <typename Container, typename Type>
        [[nodiscard]] inline PolygonContainment pointInPolygon(const Container& polygon,
                                                               Point<Type> target) noexcept {
            size_t count = polygon.size();
            if (count == 0) {
                return PolygonContainment::Outside;
            }
            if (count == 1) {
                return target == polygon[0] ? PolygonContainment::Boundary
                                            : PolygonContainment::Outside;
            }
            if (count == 2) {
                return onSegment(target, polygon[0], polygon[1]) ? PolygonContainment::Boundary
                                                                 : PolygonContainment::Outside;
            }

            int winding = 0;
            for (size_t index = 0; index < count; ++index) {
                Point<Type> current = polygon[index];
                Point<Type> next = polygon[index + 1 == count ? 0 : index + 1];
                if (onSegment(target, current, next)) {
                    return PolygonContainment::Boundary;
                }
                if (current.y <= target.y) {
                    if (next.y > target.y && (next - current).cross(target - current) > Type(0)) {
                        ++winding;
                    }
                } else {
                    if (next.y <= target.y && (next - current).cross(target - current) < Type(0)) {
                        --winding;
                    }
                }
            }
            return winding != 0 ? PolygonContainment::Inside : PolygonContainment::Outside;
        }

        template <typename Type>
        [[nodiscard]] inline Type
        convexDiameterSquared(const core::FastVector<Point<Type>>& hull) noexcept {
            size_t count = hull.size();
            if (count <= 1) {
                return Type(0);
            }
            if (count == 2) {
                return hull[0].squaredDistance(hull[1]);
            }

            auto absVal = [](Type value) noexcept { return value < Type(0) ? -value : value; };

            if (signedTwiceArea(hull) == Type(0)) {
                Point<Type> minPoint = hull[0];
                Point<Type> maxPoint = hull[0];
                for (size_t index = 1; index < count; ++index) {
                    if (hull[index].x < minPoint.x ||
                        (hull[index].x == minPoint.x && hull[index].y < minPoint.y)) {
                        minPoint = hull[index];
                    }
                    if (hull[index].x > maxPoint.x ||
                        (hull[index].x == maxPoint.x && hull[index].y > maxPoint.y)) {
                        maxPoint = hull[index];
                    }
                }
                return minPoint.squaredDistance(maxPoint);
            }

            Type best = Type(0);
            size_t antipodal = 1;
            for (size_t index = 0; index < count; ++index) {
                size_t nextIndex = index + 1 == count ? 0 : index + 1;
                Point<Type> edge = hull[nextIndex] - hull[index];
                size_t steps = 0;
                while (steps < count) {
                    best = std::max(best, hull[index].squaredDistance(hull[antipodal]));
                    best = std::max(best, hull[nextIndex].squaredDistance(hull[antipodal]));
                    size_t nextAntipodal = antipodal + 1 == count ? 0 : antipodal + 1;
                    Type currentArea = absVal(edge.cross(hull[antipodal] - hull[index]));
                    Type nextArea = absVal(edge.cross(hull[nextAntipodal] - hull[index]));
                    if (nextArea >= currentArea) {
                        antipodal = nextAntipodal;
                        ++steps;
                    } else {
                        break;
                    }
                }
                best = std::max(best, hull[index].squaredDistance(hull[antipodal]));
                best = std::max(best, hull[nextIndex].squaredDistance(hull[antipodal]));
            }
            return best;
        }

    } // namespace geometry
} // namespace maistrie

#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "point.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace maistrie {
    namespace geometry {

        class HalfPlane {
          public:
            Point<double> point;
            Point<double> direction;

            constexpr HalfPlane() noexcept = default;

            constexpr HalfPlane(Point<double> pointValue, Point<double> directionValue) noexcept
                : point(pointValue), direction(directionValue) {}

            [[nodiscard]] static constexpr HalfPlane fromPoints(Point<double> from,
                                                                Point<double> to) noexcept {
                return HalfPlane(from, to - from);
            }

            [[nodiscard]] static constexpr HalfPlane
            fromPointAndDirection(Point<double> pointValue, Point<double> directionValue) noexcept {
                return HalfPlane(pointValue, directionValue);
            }

            [[nodiscard]] inline bool outside(Point<double> target,
                                              double epsilon = 1e-9) const noexcept {
                return direction.cross(target - point) < -epsilon;
            }

            [[nodiscard]] inline Point<double> intersection(const HalfPlane& other) const noexcept {
                double denom = direction.cross(other.direction);
                MAISTRIE_ASSERT(denom != 0.0);
                double factor = (other.point - point).cross(other.direction) / denom;
                return point + direction * factor;
            }
        };

        [[nodiscard]] inline core::FastVector<Point<double>>
        halfPlaneIntersection(core::FastVector<HalfPlane> planes, double boundingLimit = 1e9,
                              double epsilon = 1e-9) {
            if (boundingLimit > 0.0) {
                planes.pushBack(HalfPlane(Point<double>(-boundingLimit, -boundingLimit),
                                          Point<double>(1.0, 0.0)));
                planes.pushBack(HalfPlane(Point<double>(boundingLimit, -boundingLimit),
                                          Point<double>(0.0, 1.0)));
                planes.pushBack(HalfPlane(Point<double>(boundingLimit, boundingLimit),
                                          Point<double>(-1.0, 0.0)));
                planes.pushBack(HalfPlane(Point<double>(-boundingLimit, boundingLimit),
                                          Point<double>(0.0, -1.0)));
            }

            if (planes.size() < 3) {
                return {};
            }

            for (size_t index = 0; index < planes.size(); ++index) {
                double length = planes[index].direction.norm();
                MAISTRIE_ASSERT(length > 0.0);
                if (length > 0.0) {
                    planes[index].direction /= length;
                }
            }

            auto isLowerHalf = [](const HalfPlane& plane) noexcept {
                return plane.direction.y < 0.0 ||
                    (plane.direction.y == 0.0 && plane.direction.x < 0.0);
            };

            planes.sort([&](const HalfPlane& left, const HalfPlane& right) noexcept {
                bool leftLower = isLowerHalf(left);
                bool rightLower = isLowerHalf(right);
                if (leftLower != rightLower) {
                    return !leftLower;
                }
                double crossValue = left.direction.cross(right.direction);
                if (crossValue != 0.0) {
                    return crossValue > 0.0;
                }
                return left.direction.cross(right.point - left.point) < 0.0;
            });

            auto areCodirectional = [&](const HalfPlane& first, const HalfPlane& second) noexcept {
                return std::abs(first.direction.cross(second.direction)) <= epsilon &&
                    first.direction.dot(second.direction) > 0.0;
            };

            core::FastVector<HalfPlane> uniquePlanes;
            uniquePlanes.reserve(planes.size());
            for (size_t index = 0; index < planes.size(); ++index) {
                const HalfPlane& candidate = planes[index];
                if (!uniquePlanes.empty() && areCodirectional(uniquePlanes.back(), candidate)) {
                    if (uniquePlanes.back().direction.cross(candidate.point -
                                                            uniquePlanes.back().point) > 0.0) {
                        uniquePlanes.back() = candidate;
                    }
                } else {
                    uniquePlanes.pushBack(candidate);
                }
            }

            if (uniquePlanes.size() >= 2 &&
                areCodirectional(uniquePlanes.back(), uniquePlanes.front())) {
                if (uniquePlanes.front().direction.cross(uniquePlanes.back().point -
                                                         uniquePlanes.front().point) > 0.0) {
                    uniquePlanes.front() = uniquePlanes.back();
                }
                uniquePlanes.popBack();
            }

            if (uniquePlanes.size() < 3) {
                return {};
            }

            core::FastVector<HalfPlane> deque(uniquePlanes.size());
            size_t head = 0;
            size_t tail = 0;
            for (size_t index = 0; index < uniquePlanes.size(); ++index) {
                const HalfPlane& current = uniquePlanes[index];

                while (tail - head >= 2) {
                    const HalfPlane& last = deque[tail - 1];
                    const HalfPlane& prevLast = deque[tail - 2];
                    if (std::abs(last.direction.cross(prevLast.direction)) <= epsilon) {
                        return {};
                    }
                    if (current.outside(last.intersection(prevLast), epsilon)) {
                        --tail;
                    } else {
                        break;
                    }
                }

                while (tail - head >= 2) {
                    if (std::abs(deque[head].direction.cross(deque[head + 1].direction)) <=
                        epsilon) {
                        return {};
                    }
                    if (current.outside(deque[head].intersection(deque[head + 1]), epsilon)) {
                        ++head;
                    } else {
                        break;
                    }
                }

                if (tail > head &&
                    std::abs(current.direction.cross(deque[tail - 1].direction)) <= epsilon) {
                    if (current.outside(deque[tail - 1].point, epsilon)) {
                        return {};
                    }
                    if (tail - head == 1) {
                        deque[tail++] = current;
                        continue;
                    }
                    return {};
                }

                deque[tail++] = current;
            }

            bool changed = true;
            while (changed && tail - head >= 3) {
                changed = false;
                while (tail - head >= 3) {
                    const HalfPlane& last = deque[tail - 1];
                    const HalfPlane& prevLast = deque[tail - 2];
                    if (std::abs(last.direction.cross(prevLast.direction)) <= epsilon) {
                        return {};
                    }
                    if (deque[head].outside(last.intersection(prevLast), epsilon)) {
                        --tail;
                        changed = true;
                    } else {
                        break;
                    }
                }
                while (tail - head >= 3) {
                    if (std::abs(deque[head].direction.cross(deque[head + 1].direction)) <=
                        epsilon) {
                        return {};
                    }
                    if (deque[tail - 1].outside(deque[head].intersection(deque[head + 1]),
                                                epsilon)) {
                        ++head;
                        changed = true;
                    } else {
                        break;
                    }
                }
            }

            if (tail - head < 3) {
                return {};
            }

            core::FastVector<Point<double>> vertices;
            vertices.reserve(tail - head);
            for (size_t index = head; index < tail; ++index) {
                size_t nextIndex = index + 1 == tail ? head : index + 1;
                double turnCross = deque[index].direction.cross(deque[nextIndex].direction);
                if (turnCross <= 0.0 ||
                    (std::abs(turnCross) <= epsilon &&
                     deque[index].direction.dot(deque[nextIndex].direction) < 0.0)) {
                    return {};
                }
                Point<double> vertex = deque[index].intersection(deque[nextIndex]);
                if (vertices.empty() || vertex.distance(vertices.back()) > epsilon) {
                    vertices.pushBack(vertex);
                }
            }

            if (vertices.size() >= 2 && vertices.front().distance(vertices.back()) <= epsilon) {
                vertices.popBack();
            }

            if (vertices.size() < 3) {
                return {};
            }

            return vertices;
        }

    } // namespace geometry
} // namespace maistrie

#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include <algorithm>
#include <cstddef>
#include <utility>

namespace maistrie {
    namespace string {

        template <typename Container>
        core::FastVector<size_t> manacherOdd(const Container& sequence) {
            size_t sizeValue = sequence.size();
            core::FastVector<size_t> radii(sizeValue, 1);
            if (sizeValue <= 1) {
                return radii;
            }

            const auto* data = sequence.data();
            size_t boxLeft = 0;
            size_t boxRight = 0;

            for (size_t center = 1; center < sizeValue; ++center) {
                size_t radius = 1;
                if (center <= boxRight) {
                    radius = std::min(boxRight - center + 1, radii[boxLeft + boxRight - center]);
                }
                while (center >= radius && center + radius < sizeValue &&
                       data[center - radius] == data[center + radius]) {
                    ++radius;
                }
                radii[center] = radius;
                if (center + radius - 1 > boxRight) {
                    boxLeft = center + 1 - radius;
                    boxRight = center + radius - 1;
                }
            }

            return radii;
        }

        template <typename Container>
        core::FastVector<size_t> manacherEven(const Container& sequence) {
            size_t sizeValue = sequence.size();
            core::FastVector<size_t> radii(sizeValue, 0);
            if (sizeValue <= 1) {
                return radii;
            }

            const auto* data = sequence.data();
            size_t boxLeft = 1;
            size_t boxRight = 0;

            for (size_t rightCenter = 1; rightCenter < sizeValue; ++rightCenter) {
                size_t radius = 0;
                if (rightCenter <= boxRight) {
                    radius = std::min(boxRight - rightCenter + 1,
                                      radii[boxLeft + boxRight + 1 - rightCenter]);
                }
                while (rightCenter > radius && rightCenter + radius < sizeValue &&
                       data[rightCenter - radius - 1] == data[rightCenter + radius]) {
                    ++radius;
                }
                radii[rightCenter] = radius;
                if (radius > 0 && rightCenter + radius - 1 > boxRight) {
                    boxLeft = rightCenter - radius;
                    boxRight = rightCenter + radius - 1;
                }
            }

            return radii;
        }

        class Manacher {

          private:
            core::FastVector<size_t> diameter;
            size_t sizeValue = 0;
            size_t longestLengthValue = 0;
            size_t longestLeftValue = 0;
            size_t longestRightValue = 0;

          public:
            Manacher() = default;

            template <typename Container> explicit Manacher(const Container& sequence) {
                sizeValue = sequence.size();
                if (sizeValue == 0) {
                    return;
                }

                size_t totalPositions = 2 * sizeValue - 1;
                diameter.assign(totalPositions, 0);
                diameter[0] = 1;
                longestLengthValue = 1;
                longestLeftValue = 0;
                longestRightValue = 0;

                const auto* data = sequence.data();
                size_t boxCenterZ = 0;
                size_t boxRight = 0;

                for (size_t positionZ = 1; positionZ < totalPositions; ++positionZ) {
                    size_t length = (positionZ & 1) ? 0 : 1;
                    if (positionZ <= 2 * boxRight) {
                        size_t mirrorZ = 2 * boxCenterZ - positionZ;
                        length = std::min(diameter[mirrorZ], 2 * boxRight - positionZ + 1);
                    }

                    while (positionZ >= length + 1 && (positionZ + length + 1) / 2 < sizeValue &&
                           data[(positionZ - length - 1) / 2] ==
                               data[(positionZ + length + 1) / 2]) {
                        length += 2;
                    }

                    diameter[positionZ] = length;

                    if (length > 0) {
                        size_t rightBound = (positionZ + length - 1) / 2;
                        if (rightBound > boxRight) {
                            boxRight = rightBound;
                            boxCenterZ = positionZ;
                        }
                        if (length > longestLengthValue) {
                            longestLengthValue = length;
                            longestLeftValue = (positionZ + 1 - length) / 2;
                            longestRightValue = rightBound;
                        }
                    }
                }
            }

            [[nodiscard]] size_t oddRadius(size_t center) const noexcept {
                MAISTRIE_ASSERT(center < sizeValue);
                return (diameter[2 * center] + 1) / 2;
            }

            [[nodiscard]] size_t evenRadius(size_t rightCenter) const noexcept {
                MAISTRIE_ASSERT(rightCenter < sizeValue);
                return rightCenter == 0 ? 0 : diameter[2 * rightCenter - 1] / 2;
            }

            [[nodiscard]] bool isPalindrome(size_t left, size_t right) const noexcept {
                MAISTRIE_ASSERT(left <= right && right < sizeValue);
                return diameter[left + right] >= right - left + 1;
            }

            [[nodiscard]] size_t longestLength() const noexcept {
                return longestLengthValue;
            }

            [[nodiscard]] std::pair<size_t, size_t> longestRange() const noexcept {
                return {longestLeftValue, longestRightValue};
            }

            [[nodiscard]] size_t size() const noexcept {
                return sizeValue;
            }
        };

    } // namespace string
} // namespace maistrie

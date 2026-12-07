#pragma once

#include "../container/swissHashMap.hpp"
#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "../ds/sparseTable.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <type_traits>
#include <utility>

namespace maistrie {
namespace string {

    class SuffixArray {

    private:
        size_t sizeValue = 0;
        size_t rmqStride = 0;
        core::FastVector<size_t> rmqTable;
        bool queriesBuilt = false;

        static void induceSort(
            core::FastVector<int32_t>& suffixArray,
            const int32_t* text,
            int32_t length,
            const core::FastVector<bool>& isS,
            const core::FastVector<int32_t>& bucketHeads,
            const core::FastVector<int32_t>& bucketTails
        ) {
            core::FastVector<int32_t> headPointers(bucketHeads);
            for (int32_t index = 0; index < length; ++index) {
                int32_t position = suffixArray[static_cast<size_t>(index)];
                if (position > 0 && !isS[static_cast<size_t>(position - 1)]) {
                    int32_t symbol = text[position - 1];
                    suffixArray[static_cast<size_t>(headPointers[static_cast<size_t>(symbol)]++)] =
                        position - 1;
                }
            }

            core::FastVector<int32_t> tailPointers(bucketTails);
            for (int32_t index = length - 1; index >= 0; --index) {
                int32_t position = suffixArray[static_cast<size_t>(index)];
                if (position > 0 && isS[static_cast<size_t>(position - 1)]) {
                    int32_t symbol = text[position - 1];
                    suffixArray[static_cast<size_t>(--tailPointers[static_cast<size_t>(symbol)])] =
                        position - 1;
                }
            }
        }

        static core::FastVector<int32_t>
        saIs(const int32_t* text, int32_t length, int32_t alphabetSize) {
            if (length == 1) {
                return core::FastVector<int32_t>{0};
            }
            if (length == 2) {
                return core::FastVector<int32_t>{1, 0};
            }

            core::FastVector<bool> isS(static_cast<size_t>(length), false);
            isS[static_cast<size_t>(length - 1)] = true;
            for (int32_t index = length - 2; index >= 0; --index) {
                size_t current = static_cast<size_t>(index);
                isS[current] = (text[index] < text[index + 1])
                    || (text[index] == text[index + 1] && isS[current + 1]);
            }

            auto isLms = [&isS](int32_t position) -> bool {
                return position > 0 && isS[static_cast<size_t>(position)]
                    && !isS[static_cast<size_t>(position - 1)];
            };

            core::FastVector<int32_t> lmsPositions;
            lmsPositions.reserve(static_cast<size_t>(length / 2 + 1));
            for (int32_t index = 1; index < length; ++index) {
                if (isLms(index)) {
                    lmsPositions.pushBack(index);
                }
            }

            core::FastVector<int32_t> bucketSizes(static_cast<size_t>(alphabetSize), 0);
            for (int32_t index = 0; index < length; ++index) {
                ++bucketSizes[static_cast<size_t>(text[index])];
            }

            core::FastVector<int32_t> bucketHeads(static_cast<size_t>(alphabetSize));
            core::FastVector<int32_t> bucketTails(static_cast<size_t>(alphabetSize));
            int32_t cumulative = 0;
            for (int32_t symbol = 0; symbol < alphabetSize; ++symbol) {
                size_t symbolIndex = static_cast<size_t>(symbol);
                bucketHeads[symbolIndex] = cumulative;
                cumulative += bucketSizes[symbolIndex];
                bucketTails[symbolIndex] = cumulative;
            }

            core::FastVector<int32_t> suffixArray(static_cast<size_t>(length), -1);
            {
                core::FastVector<int32_t> tailPointers(bucketTails);
                for (size_t index = 0; index < lmsPositions.size(); ++index) {
                    int32_t position = lmsPositions[index];
                    int32_t symbol = text[position];
                    suffixArray[static_cast<size_t>(--tailPointers[static_cast<size_t>(symbol)])] =
                        position;
                }
            }
            induceSort(suffixArray, text, length, isS, bucketHeads, bucketTails);

            int32_t lmsCount = static_cast<int32_t>(lmsPositions.size());
            core::FastVector<int32_t> lmsNames(static_cast<size_t>(length), -1);
            int32_t currentName = 0;
            int32_t previousPosition = length - 1;
            lmsNames[static_cast<size_t>(previousPosition)] = 0;

            for (int32_t index = 1; index < length; ++index) {
                int32_t position = suffixArray[static_cast<size_t>(index)];
                if (!isLms(position)) {
                    continue;
                }
                bool isDifferent = false;
                for (int32_t offset = 0;; ++offset) {
                    if (text[position + offset] != text[previousPosition + offset]
                        || isS[static_cast<size_t>(position + offset)]
                            != isS[static_cast<size_t>(previousPosition + offset)]) {
                        isDifferent = true;
                        break;
                    }
                    if (offset > 0
                        && (isLms(position + offset) || isLms(previousPosition + offset))) {
                        break;
                    }
                }
                if (isDifferent) {
                    ++currentName;
                }
                lmsNames[static_cast<size_t>(position)] = currentName;
                previousPosition = position;
            }

            core::FastVector<int32_t> reducedText(static_cast<size_t>(lmsCount));
            for (int32_t index = 0; index < lmsCount; ++index) {
                reducedText[static_cast<size_t>(index)] =
                    lmsNames[static_cast<size_t>(lmsPositions[static_cast<size_t>(index)])];
            }

            core::FastVector<int32_t> reducedSuffixArray(static_cast<size_t>(lmsCount));
            if (currentName + 1 < lmsCount) {
                reducedSuffixArray = saIs(reducedText.data(), lmsCount, currentName + 1);
            } else {
                for (int32_t index = 0; index < lmsCount; ++index) {
                    reducedSuffixArray[static_cast<size_t>(
                        reducedText[static_cast<size_t>(index)]
                    )] = index;
                }
            }

            suffixArray.assign(static_cast<size_t>(length), -1);
            {
                core::FastVector<int32_t> tailPointers(bucketTails);
                for (int32_t index = lmsCount - 1; index >= 0; --index) {
                    int32_t lmsIndex = reducedSuffixArray[static_cast<size_t>(index)];
                    int32_t position = lmsPositions[static_cast<size_t>(lmsIndex)];
                    int32_t symbol = text[position];
                    suffixArray[static_cast<size_t>(--tailPointers[static_cast<size_t>(symbol)])] =
                        position;
                }
            }
            induceSort(suffixArray, text, length, isS, bucketHeads, bucketTails);
            return suffixArray;
        }

        [[nodiscard]] size_t queryLcpRmq(size_t left, size_t right) const noexcept {
            MAISTRIE_ASSERT(left <= right && right < rmqStride);
            size_t level = ds::calculateLog2(right - left + 1);
            size_t rowOffset = level * rmqStride;
            return std::min(
                rmqTable[rowOffset + left],
                rmqTable[rowOffset + right - (size_t(1) << level) + 1]
            );
        }

    public:
        core::FastVector<size_t> sa;
        core::FastVector<size_t> rank;
        core::FastVector<size_t> lcp;

        SuffixArray() = default;

        template <typename Container>
        explicit SuffixArray(const Container& sequence, bool buildQueries = true) {
            sizeValue = sequence.size();
            if (sizeValue == 0) {
                queriesBuilt = buildQueries;
                return;
            }
            if (sizeValue == 1) {
                sa.assign(1, 0);
                rank.assign(1, 0);
                queriesBuilt = buildQueries;
                return;
            }

            using ValueType = std::decay_t<decltype(sequence[0])>;
            core::FastVector<int32_t> encoded(sizeValue + 1);
            int32_t alphabetSize = 0;

            if constexpr (std::is_same_v<ValueType, char>
                          || std::is_same_v<ValueType, unsigned char>) {
                int32_t symbolMap[256] = {};
                for (size_t index = 0; index < sizeValue; ++index) {
                    symbolMap[static_cast<uint8_t>(sequence[index])] = 1;
                }
                int32_t nextCode = 1;
                for (int32_t byteValue = 0; byteValue < 256; ++byteValue) {
                    if (symbolMap[byteValue] != 0) {
                        symbolMap[byteValue] = nextCode++;
                    }
                }
                for (size_t index = 0; index < sizeValue; ++index) {
                    encoded[index] = symbolMap[static_cast<uint8_t>(sequence[index])];
                }
                encoded[sizeValue] = 0;
                alphabetSize = nextCode;
            } else {
                core::FastVector<ValueType> sortedValues;
                sortedValues.reserve(sizeValue);
                for (size_t index = 0; index < sizeValue; ++index) {
                    sortedValues.pushBack(sequence[index]);
                }
                bool useCodeMap = false;
                if constexpr (std::is_integral_v<ValueType>
                              && (sizeof(ValueType) == 4 || sizeof(ValueType) == 8)) {
                    if (!std::is_sorted(sortedValues.begin(), sortedValues.end())) {
                        if (std::is_sorted(
                                sortedValues.begin(),
                                sortedValues.end(),
                                std::greater<ValueType>()
                            )) {
                            sortedValues.reverse();
                        } else {
                            sortedValues.radixSort();
                            useCodeMap = true;
                        }
                    }
                } else {
                    sortedValues.sort();
                }
                sortedValues.unique();
                if constexpr (std::is_integral_v<ValueType>
                              && (sizeof(ValueType) == 4 || sizeof(ValueType) == 8)) {
                    if (useCodeMap) {
                        container::SwissHashMap<ValueType, int32_t> codes(sortedValues.size() * 2);
                        for (size_t index = 0; index < sortedValues.size(); ++index) {
                            codes[sortedValues[index]] = static_cast<int32_t>(index) + 1;
                        }
                        for (size_t index = 0; index < sizeValue; ++index) {
                            encoded[index] = *codes.find(sequence[index]);
                        }
                    }
                }
                if (!useCodeMap) {
                    for (size_t index = 0; index < sizeValue; ++index) {
                        auto it = std::lower_bound(
                            sortedValues.begin(),
                            sortedValues.end(),
                            sequence[index]
                        );
                        encoded[index] = static_cast<int32_t>(it - sortedValues.begin()) + 1;
                    }
                }
                encoded[sizeValue] = 0;
                alphabetSize = static_cast<int32_t>(sortedValues.size()) + 1;
            }

            core::FastVector<int32_t> rawSa =
                saIs(encoded.data(), static_cast<int32_t>(sizeValue + 1), alphabetSize);

            sa.resize(sizeValue);
            rank.resize(sizeValue);
            for (size_t index = 0; index < sizeValue; ++index) {
                size_t suffixStart = static_cast<size_t>(rawSa[index + 1]);
                sa[index] = suffixStart;
                rank[suffixStart] = index;
            }

            lcp.assign(sizeValue - 1, 0);
            size_t matched = 0;
            for (size_t index = 0; index < sizeValue; ++index) {
                size_t currentRank = rank[index];
                if (currentRank == sizeValue - 1) {
                    matched = 0;
                    continue;
                }
                size_t nextSuffix = sa[currentRank + 1];
                while (index + matched < sizeValue && nextSuffix + matched < sizeValue
                       && sequence[index + matched] == sequence[nextSuffix + matched]) {
                    ++matched;
                }
                lcp[currentRank] = matched;
                if (matched > 0) {
                    --matched;
                }
            }

            if (buildQueries) {
                buildLcpQueries();
            }
        }

        [[nodiscard]] size_t size() const noexcept {
            return sizeValue;
        }

        void buildLcpQueries() {
            if (queriesBuilt) {
                return;
            }
            if (lcp.empty()) {
                rmqStride = 0;
                rmqTable.clear();
                queriesBuilt = true;
                return;
            }
            rmqStride = lcp.size();
            size_t levels = ds::calculateLog2(rmqStride) + 1;
            rmqTable.resize(levels * rmqStride);
            for (size_t index = 0; index < rmqStride; ++index) {
                rmqTable[index] = lcp[index];
            }
            for (size_t level = 1; level < levels; ++level) {
                size_t rowOffset = level * rmqStride;
                size_t previousRowOffset = (level - 1) * rmqStride;
                size_t halfSpan = size_t(1) << (level - 1);
                size_t span = size_t(1) << level;
                for (size_t index = 0; index + span <= rmqStride; ++index) {
                    rmqTable[rowOffset + index] = std::min(
                        rmqTable[previousRowOffset + index],
                        rmqTable[previousRowOffset + index + halfSpan]
                    );
                }
            }
            queriesBuilt = true;
        }

        [[nodiscard]] bool hasLcpQueries() const noexcept {
            return queriesBuilt;
        }

        [[nodiscard]] size_t longestCommonPrefix(size_t firstPos, size_t secondPos) const noexcept {
            MAISTRIE_ASSERT(firstPos < sizeValue && secondPos < sizeValue);
            if (firstPos == secondPos) {
                return sizeValue - firstPos;
            }
            MAISTRIE_ASSERT(queriesBuilt);
            size_t firstRank = rank[firstPos];
            size_t secondRank = rank[secondPos];
            if (firstRank > secondRank) {
                std::swap(firstRank, secondRank);
            }
            return queryLcpRmq(firstRank, secondRank - 1);
        }

        [[nodiscard]] int
        compareSubstrings(size_t left1, size_t right1, size_t left2, size_t right2) const noexcept {
            MAISTRIE_ASSERT(left1 <= right1 && right1 < sizeValue);
            MAISTRIE_ASSERT(left2 <= right2 && right2 < sizeValue);
            size_t firstLength = right1 - left1 + 1;
            size_t secondLength = right2 - left2 + 1;
            size_t minLength = std::min(firstLength, secondLength);
            MAISTRIE_ASSERT(queriesBuilt || left1 == left2);
            size_t common = longestCommonPrefix(left1, left2);
            if (common >= minLength) {
                if (firstLength < secondLength) {
                    return -1;
                }
                if (firstLength > secondLength) {
                    return 1;
                }
                return 0;
            }
            return rank[left1] < rank[left2] ? -1 : 1;
        }
    };

} // namespace string
} // namespace maistrie

#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "../maths/bits.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>

namespace maistrie {
namespace container {

    class DynamicBitset {
    private:
        size_t sizeValue = 0;
        core::FastVector<uint64_t> blocks;

        void trimUnusedBits() noexcept {
            size_t remainder = sizeValue & 63;
            if (remainder != 0 && !blocks.empty()) {
                blocks.back() &= (uint64_t(1) << remainder) - 1;
            }
        }

    public:
        static constexpr size_t npos = static_cast<size_t>(-1);

        class Reference {
        private:
            uint64_t* blockPtr;
            uint64_t mask;

            friend class DynamicBitset;

            Reference(uint64_t* wordPtr, uint64_t bitMask) noexcept :
                blockPtr(wordPtr), mask(bitMask) {}

        public:
            Reference(const Reference&) = default;

            Reference& operator=(bool value) noexcept {
                *blockPtr =
                    (*blockPtr & ~mask) | ((uint64_t(0) - static_cast<uint64_t>(value)) & mask);
                return *this;
            }

            Reference& operator=(const Reference& other) noexcept {
                return *this = static_cast<bool>(other);
            }

            operator bool() const noexcept {
                return (*blockPtr & mask) != 0;
            }

            bool operator~() const noexcept {
                return (*blockPtr & mask) == 0;
            }

            Reference& flip() noexcept {
                *blockPtr ^= mask;
                return *this;
            }
        };

        DynamicBitset() = default;

        explicit DynamicBitset(size_t bitCount, bool initialValue = false) :
            sizeValue(bitCount),
            blocks((bitCount + 63) >> 6, initialValue ? ~uint64_t(0) : uint64_t(0)) {
            if (initialValue) {
                trimUnusedBits();
            }
        }

        explicit DynamicBitset(const std::string& binaryString) :
            sizeValue(binaryString.size()), blocks((binaryString.size() + 63) >> 6, uint64_t(0)) {
            for (size_t i = 0; i < sizeValue; ++i) {
                char ch = binaryString[i];
                MAISTRIE_ASSERT(ch == '0' || ch == '1');
                if (ch == '1') {
                    blocks[i >> 6] |= (uint64_t(1) << (i & 63));
                }
            }
        }

        Reference operator[](size_t index) noexcept {
            MAISTRIE_ASSERT(index < sizeValue);
            return Reference(&blocks[index >> 6], uint64_t(1) << (index & 63));
        }

        bool operator[](size_t index) const noexcept {
            MAISTRIE_ASSERT(index < sizeValue);
            return (blocks[index >> 6] & (uint64_t(1) << (index & 63))) != 0;
        }

        DynamicBitset& set(size_t index) noexcept {
            MAISTRIE_ASSERT(index < sizeValue);
            blocks[index >> 6] |= (uint64_t(1) << (index & 63));
            return *this;
        }

        DynamicBitset& set(size_t index, bool val) noexcept {
            MAISTRIE_ASSERT(index < sizeValue);
            size_t bitOffset = index & 63;
            uint64_t& word = blocks[index >> 6];
            word = (word & ~(uint64_t(1) << bitOffset)) | (static_cast<uint64_t>(val) << bitOffset);
            return *this;
        }

        DynamicBitset& clear(size_t index) noexcept {
            MAISTRIE_ASSERT(index < sizeValue);
            blocks[index >> 6] &= ~(uint64_t(1) << (index & 63));
            return *this;
        }

        DynamicBitset& toggle(size_t index) noexcept {
            MAISTRIE_ASSERT(index < sizeValue);
            blocks[index >> 6] ^= (uint64_t(1) << (index & 63));
            return *this;
        }

        [[nodiscard]] bool check(size_t index) const noexcept {
            MAISTRIE_ASSERT(index < sizeValue);
            return (blocks[index >> 6] & (uint64_t(1) << (index & 63))) != 0;
        }

        DynamicBitset& setAll() noexcept {
            std::fill(blocks.begin(), blocks.end(), ~uint64_t(0));
            trimUnusedBits();
            return *this;
        }

        DynamicBitset& clearAll() noexcept {
            std::fill(blocks.begin(), blocks.end(), uint64_t(0));
            return *this;
        }

        DynamicBitset& flipAll() noexcept {
            size_t count = blocks.size();
            uint64_t* destination = blocks.data();
            size_t i = 0;
            for (; i + 4 <= count; i += 4) {
                destination[i] = ~destination[i];
                destination[i + 1] = ~destination[i + 1];
                destination[i + 2] = ~destination[i + 2];
                destination[i + 3] = ~destination[i + 3];
            }
            for (; i < count; ++i) {
                destination[i] = ~destination[i];
            }
            trimUnusedBits();
            return *this;
        }

        void resize(size_t newSize, bool fillValue = false) {
            if (newSize == sizeValue) {
                return;
            }
            size_t newBlocks = (newSize + 63) >> 6;
            if (newSize < sizeValue) {
                blocks.resize(newBlocks);
                sizeValue = newSize;
                trimUnusedBits();
                return;
            }
            size_t oldBlocks = blocks.size();
            if (fillValue && (sizeValue & 63) != 0) {
                blocks[oldBlocks - 1] |= (~uint64_t(0)) << (sizeValue & 63);
            }
            if (newBlocks > oldBlocks) {
                blocks.resize(newBlocks);
                uint64_t wordFill = fillValue ? ~uint64_t(0) : uint64_t(0);
                std::fill(blocks.data() + oldBlocks, blocks.data() + newBlocks, wordFill);
            }
            sizeValue = newSize;
            trimUnusedBits();
        }

        DynamicBitset& operator&=(const DynamicBitset& other) noexcept {
            MAISTRIE_ASSERT(sizeValue == other.sizeValue);
            size_t count = blocks.size();
            uint64_t* destination = blocks.data();
            const uint64_t* source = other.blocks.data();
            size_t i = 0;
            for (; i + 4 <= count; i += 4) {
                destination[i] &= source[i];
                destination[i + 1] &= source[i + 1];
                destination[i + 2] &= source[i + 2];
                destination[i + 3] &= source[i + 3];
            }
            for (; i < count; ++i) {
                destination[i] &= source[i];
            }
            return *this;
        }

        DynamicBitset& operator|=(const DynamicBitset& other) noexcept {
            MAISTRIE_ASSERT(sizeValue == other.sizeValue);
            size_t count = blocks.size();
            uint64_t* destination = blocks.data();
            const uint64_t* source = other.blocks.data();
            size_t i = 0;
            for (; i + 4 <= count; i += 4) {
                destination[i] |= source[i];
                destination[i + 1] |= source[i + 1];
                destination[i + 2] |= source[i + 2];
                destination[i + 3] |= source[i + 3];
            }
            for (; i < count; ++i) {
                destination[i] |= source[i];
            }
            return *this;
        }

        DynamicBitset& operator^=(const DynamicBitset& other) noexcept {
            MAISTRIE_ASSERT(sizeValue == other.sizeValue);
            size_t count = blocks.size();
            uint64_t* destination = blocks.data();
            const uint64_t* source = other.blocks.data();
            size_t i = 0;
            for (; i + 4 <= count; i += 4) {
                destination[i] ^= source[i];
                destination[i + 1] ^= source[i + 1];
                destination[i + 2] ^= source[i + 2];
                destination[i + 3] ^= source[i + 3];
            }
            for (; i < count; ++i) {
                destination[i] ^= source[i];
            }
            return *this;
        }

        [[nodiscard]] DynamicBitset operator~() const {
            DynamicBitset result(*this);
            result.flipAll();
            return result;
        }

        [[nodiscard]] DynamicBitset operator&(const DynamicBitset& other) const {
            DynamicBitset result(*this);
            result &= other;
            return result;
        }

        [[nodiscard]] DynamicBitset operator|(const DynamicBitset& other) const {
            DynamicBitset result(*this);
            result |= other;
            return result;
        }

        [[nodiscard]] DynamicBitset operator^(const DynamicBitset& other) const {
            DynamicBitset result(*this);
            result ^= other;
            return result;
        }

        [[nodiscard]] bool operator==(const DynamicBitset& other) const noexcept {
            if (sizeValue != other.sizeValue) {
                return false;
            }
            for (size_t i = 0; i < blocks.size(); ++i) {
                if (blocks[i] != other.blocks[i]) {
                    return false;
                }
            }
            return true;
        }

        [[nodiscard]] bool operator!=(const DynamicBitset& other) const noexcept {
            return !(*this == other);
        }

        [[nodiscard]] bool isSubsetOf(const DynamicBitset& other) const noexcept {
            MAISTRIE_ASSERT(sizeValue == other.sizeValue);
            for (size_t i = 0; i < blocks.size(); ++i) {
                if ((blocks[i] & ~other.blocks[i]) != 0) {
                    return false;
                }
            }
            return true;
        }

        [[nodiscard]] bool isDisjointFrom(const DynamicBitset& other) const noexcept {
            MAISTRIE_ASSERT(sizeValue == other.sizeValue);
            for (size_t i = 0; i < blocks.size(); ++i) {
                if ((blocks[i] & other.blocks[i]) != 0) {
                    return false;
                }
            }
            return true;
        }

        DynamicBitset& operator<<=(size_t shift) noexcept {
            if (shift == 0 || blocks.empty()) {
                return *this;
            }
            size_t wordShift = shift >> 6;
            if (wordShift >= blocks.size()) {
                clearAll();
                return *this;
            }
            size_t bitOffset = shift & 63;
            if (bitOffset == 0) {
                for (size_t i = blocks.size(); i-- > wordShift;) {
                    blocks[i] = blocks[i - wordShift];
                }
            } else {
                size_t reverseOffset = 64 - bitOffset;
                for (size_t i = blocks.size() - 1; i > wordShift; --i) {
                    blocks[i] = (blocks[i - wordShift] << bitOffset)
                        | (blocks[i - wordShift - 1] >> reverseOffset);
                }
                blocks[wordShift] = blocks[0] << bitOffset;
            }
            std::fill_n(blocks.data(), wordShift, uint64_t(0));
            trimUnusedBits();
            return *this;
        }

        DynamicBitset& operator>>=(size_t shift) noexcept {
            if (shift == 0 || blocks.empty()) {
                return *this;
            }
            size_t wordShift = shift >> 6;
            if (wordShift >= blocks.size()) {
                clearAll();
                return *this;
            }
            size_t bitOffset = shift & 63;
            size_t limit = blocks.size() - wordShift;
            if (bitOffset == 0) {
                for (size_t i = 0; i < limit; ++i) {
                    blocks[i] = blocks[i + wordShift];
                }
            } else {
                size_t reverseOffset = 64 - bitOffset;
                for (size_t i = 0; i + 1 < limit; ++i) {
                    blocks[i] = (blocks[i + wordShift] >> bitOffset)
                        | (blocks[i + wordShift + 1] << reverseOffset);
                }
                blocks[limit - 1] = blocks[blocks.size() - 1] >> bitOffset;
            }
            std::fill_n(blocks.data() + limit, wordShift, uint64_t(0));
            return *this;
        }

        [[nodiscard]] DynamicBitset operator<<(size_t shift) const {
            DynamicBitset result(*this);
            result <<= shift;
            return result;
        }

        [[nodiscard]] DynamicBitset operator>>(size_t shift) const {
            DynamicBitset result(*this);
            result >>= shift;
            return result;
        }

        [[nodiscard]] size_t size() const noexcept {
            return sizeValue;
        }

        [[nodiscard]] bool empty() const noexcept {
            return sizeValue == 0;
        }

        [[nodiscard]] bool isEmpty() const noexcept {
            return !any();
        }

        [[nodiscard]] bool any() const noexcept {
            for (size_t i = 0; i < blocks.size(); ++i) {
                if (blocks[i] != 0) {
                    return true;
                }
            }
            return false;
        }

        [[nodiscard]] bool none() const noexcept {
            return !any();
        }

        [[nodiscard]] bool all() const noexcept {
            size_t fullBlocks = sizeValue >> 6;
            for (size_t i = 0; i < fullBlocks; ++i) {
                if (blocks[i] != ~uint64_t(0)) {
                    return false;
                }
            }
            size_t remainder = sizeValue & 63;
            if (remainder != 0) {
                uint64_t expectedMask = (uint64_t(1) << remainder) - 1;
                if (blocks.back() != expectedMask) {
                    return false;
                }
            }
            return true;
        }

        [[nodiscard]] size_t count() const noexcept {
            size_t count = blocks.size();
            const uint64_t* source = blocks.data();
            size_t first = 0, second = 0, third = 0, fourth = 0;
            size_t i = 0;
            for (; i + 4 <= count; i += 4) {
                first += static_cast<size_t>(mathematics::countSetBits(source[i]));
                second += static_cast<size_t>(mathematics::countSetBits(source[i + 1]));
                third += static_cast<size_t>(mathematics::countSetBits(source[i + 2]));
                fourth += static_cast<size_t>(mathematics::countSetBits(source[i + 3]));
            }
            size_t total = first + second + third + fourth;
            for (; i < count; ++i) {
                total += static_cast<size_t>(mathematics::countSetBits(source[i]));
            }
            return total;
        }

        [[nodiscard]] uint64_t* data() noexcept {
            return blocks.data();
        }

        [[nodiscard]] const uint64_t* data() const noexcept {
            return blocks.data();
        }

        [[nodiscard]] size_t blockCount() const noexcept {
            return blocks.size();
        }

        [[nodiscard]] size_t findFirst() const noexcept {
            for (size_t i = 0; i < blocks.size(); ++i) {
                if (blocks[i] != 0) {
                    return (i << 6)
                        + static_cast<size_t>(mathematics::countTrailingZeros(blocks[i]));
                }
            }
            return npos;
        }

        [[nodiscard]] size_t findNext(size_t prevIndex) const noexcept {
            size_t nextIndex = prevIndex + 1;
            if (prevIndex >= sizeValue || nextIndex >= sizeValue) {
                return npos;
            }
            size_t wordIndex = nextIndex >> 6;
            uint64_t maskedWord = blocks[wordIndex] & ((~uint64_t(0)) << (nextIndex & 63));
            if (maskedWord != 0) {
                return (wordIndex << 6)
                    + static_cast<size_t>(mathematics::countTrailingZeros(maskedWord));
            }
            for (size_t i = wordIndex + 1; i < blocks.size(); ++i) {
                if (blocks[i] != 0) {
                    return (i << 6)
                        + static_cast<size_t>(mathematics::countTrailingZeros(blocks[i]));
                }
            }
            return npos;
        }

        template <typename Callback>
        void forEachSetBit(Callback&& callback) const {
            for (size_t i = 0; i < blocks.size(); ++i) {
                uint64_t word = blocks[i];
                size_t base = i << 6;
                while (word != 0) {
                    size_t bit = static_cast<size_t>(mathematics::countTrailingZeros(word));
                    callback(base + bit);
                    word &= word - 1;
                }
            }
        }
    };

} // namespace container
} // namespace maistrie

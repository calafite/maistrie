#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "hashMap.hpp"
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

namespace maistrie {
namespace container {

    template <typename KeyType, typename ValueType, typename HashFunction = CustomHash<KeyType>>
    class SwissHashMap {
    public:
        class Entry {
        public:
            KeyType key;
            ValueType value;
        };

    private:
        static constexpr size_t GROUP_SIZE = 8;
        static constexpr uint16_t EPOCH_STEP = 0x0100;
        static constexpr uint16_t EPOCH_LIMIT = 0xFF00;
        static constexpr uint16_t FINGERPRINT_MASK = 0x00FF;

        size_t capacityValue;
        size_t maskValue;
        uint32_t shiftValue;
        size_t sizeValue;
        size_t tombstoneCount;
        uint16_t epochTag;
        core::FastVector<Entry> table;
        core::FastVector<uint16_t> control;
        HashFunction hasher;

        inline uint64_t hashOf(const KeyType& key) const {
            if constexpr (std::is_same_v<HashFunction, CustomHash<KeyType>>) {
                return static_cast<uint64_t>(hasher(key));
            } else {
                return static_cast<uint64_t>(hasher(key)) * 0x9e3779b97f4a7c15ULL;
            }
        }

        inline size_t homeOf(uint64_t hash) const {
            return static_cast<size_t>(hash >> shiftValue);
        }

        inline uint16_t liveTag(uint64_t hash) const {
            uint8_t fingerprint = static_cast<uint8_t>(hash ^ (hash >> 32));
            fingerprint = static_cast<uint8_t>(fingerprint + (fingerprint == 0));
            return static_cast<uint16_t>(epochTag | fingerprint);
        }

        void setCapacityMetrics(size_t minimumCapacity) {
            size_t targetCapacity = 16;
            uint32_t log2Capacity = 4;
            while (targetCapacity < minimumCapacity) {
                targetCapacity <<= 1;
                ++log2Capacity;
            }
            capacityValue = targetCapacity;
            maskValue = capacityValue - 1;
            shiftValue = 64 - log2Capacity;
        }

        void rehash(size_t newCapacity) {
            size_t oldCapacity = capacityValue;
            uint16_t oldEpochTag = epochTag;
            core::FastVector<Entry> oldTable = std::move(table);
            core::FastVector<uint16_t> oldControl = std::move(control);

            setCapacityMetrics(newCapacity);
            table = core::FastVector<Entry>(capacityValue);
            control = core::FastVector<uint16_t>(capacityValue, 0);
            epochTag = EPOCH_STEP;
            sizeValue = 0;
            tombstoneCount = 0;

            for (size_t index = 0; index < oldCapacity; ++index) {
                uint16_t oldTag = oldControl[index];
                if ((oldTag & ~FINGERPRINT_MASK) == oldEpochTag
                    && (oldTag & FINGERPRINT_MASK) != 0) {
                    uint64_t hash = hashOf(oldTable[index].key);
                    size_t position = homeOf(hash);
                    while (control[position] >= epochTag) {
                        position = (position + 1) & maskValue;
                    }
                    control[position] = liveTag(hash);
                    table[position].key = std::move(oldTable[index].key);
                    table[position].value = std::move(oldTable[index].value);
                    ++sizeValue;
                }
            }
        }

        template <typename KeyArgument>
        size_t findOrInsertSlot(KeyArgument&& key) {
            if ((sizeValue + tombstoneCount + 1) * 2 > capacityValue) {
                rehash((sizeValue + 1) * 2 > capacityValue ? capacityValue << 1 : capacityValue);
            }

            uint64_t hash = hashOf(key);
            uint16_t tag = liveTag(hash);
            size_t position = homeOf(hash);
            size_t firstTombstone = capacityValue;

            while (true) {
                for (size_t offset = 0; offset < GROUP_SIZE; ++offset) {
                    size_t slot = (position + offset) & maskValue;
                    uint16_t current = control[slot];
                    if (current == tag && table[slot].key == key) {
                        return slot;
                    }
                    if (current < epochTag) {
                        size_t target = slot;
                        if (firstTombstone != capacityValue) {
                            target = firstTombstone;
                            --tombstoneCount;
                        }
                        control[target] = tag;
                        table[target].key = std::forward<KeyArgument>(key);
                        table[target].value = ValueType();
                        ++sizeValue;
                        return target;
                    }
                    if (current == epochTag && firstTombstone == capacityValue) {
                        firstTombstone = slot;
                    }
                }
                position = (position + GROUP_SIZE) & maskValue;
            }
        }

        size_t findIndex(const KeyType& key) const {
            MAISTRIE_ASSERT(capacityValue > 0);
            uint64_t hash = hashOf(key);
            uint16_t tag = liveTag(hash);
            size_t position = homeOf(hash);

            while (true) {
                for (size_t offset = 0; offset < GROUP_SIZE; ++offset) {
                    size_t slot = (position + offset) & maskValue;
                    uint16_t current = control[slot];
                    if (current == tag && table[slot].key == key) {
                        return slot;
                    }
                    if (current < epochTag) {
                        return capacityValue;
                    }
                }
                position = (position + GROUP_SIZE) & maskValue;
            }
        }

    public:
        SwissHashMap(size_t initialCapacity = 16) :
            sizeValue(0), tombstoneCount(0), epochTag(EPOCH_STEP) {
            setCapacityMetrics(initialCapacity);
            table = core::FastVector<Entry>(capacityValue);
            control = core::FastVector<uint16_t>(capacityValue, 0);
        }

        ValueType& operator[](const KeyType& key) {
            size_t position = findOrInsertSlot(key);
            return table[position].value;
        }

        void insert(KeyType key, ValueType value) {
            size_t position = findOrInsertSlot(std::move(key));
            table[position].value = std::move(value);
        }

        ValueType* find(const KeyType& key) {
            size_t position = findIndex(key);
            return position == capacityValue ? nullptr : &table[position].value;
        }

        const ValueType* find(const KeyType& key) const {
            size_t position = findIndex(key);
            return position == capacityValue ? nullptr : &table[position].value;
        }

        bool erase(const KeyType& key) {
            size_t position = findIndex(key);
            if (position == capacityValue) {
                return false;
            }
            control[position] = epochTag;
            ++tombstoneCount;
            --sizeValue;
            return true;
        }

        bool count(const KeyType& key) const {
            return findIndex(key) != capacityValue;
        }

        size_t size() const noexcept {
            return sizeValue;
        }

        bool empty() const noexcept {
            return sizeValue == 0;
        }

        void reserve(size_t minimumEntries) {
            if (minimumEntries > capacityValue / 2) {
                size_t targetCapacity = capacityValue;
                while (targetCapacity / 2 < minimumEntries) {
                    targetCapacity <<= 1;
                }
                rehash(targetCapacity);
            }
        }

        void clear() noexcept {
            sizeValue = 0;
            tombstoneCount = 0;
            if (MAISTRIE_UNLIKELY(epochTag == EPOCH_LIMIT)) {
                for (size_t index = 0; index < capacityValue; ++index) {
                    control[index] = 0;
                }
                epochTag = EPOCH_STEP;
            } else {
                epochTag = static_cast<uint16_t>(epochTag + EPOCH_STEP);
            }
        }
    };

} // namespace container
} // namespace maistrie

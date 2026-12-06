#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <type_traits>
#include <utility>

#ifndef MAISTRIE_UNLIKELY
    #if defined(__GNUC__) || defined(__clang__)
        #define MAISTRIE_UNLIKELY(x) __builtin_expect(!!(x), 0)
    #else
        #define MAISTRIE_UNLIKELY(x) (x)
    #endif
#endif

namespace maistrie {
namespace container {

    template <typename Type>
    class IsPair : public std::false_type {
    public:
    };

    template <typename Type1, typename Type2>
    class IsPair<std::pair<Type1, Type2>> : public std::true_type {
    public:
    };

    template <typename Type>
    class CustomHash {
    public:
        static uint64_t splitMix64(uint64_t value) {
            value += 0x9e3779b97f4a7c15;
            value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9;
            value = (value ^ (value >> 27)) * 0x94d049bb133111eb;
            return value ^ (value >> 31);
        }

        size_t operator()(const Type& value) const {
            if constexpr (IsPair<Type>::value) {
                size_t seed = std::hash<typename Type::first_type>{}(value.first);
                seed ^= std::hash<typename Type::second_type>{}(value.second) + 0x9e3779b9
                    + (seed << 6) + (seed >> 2);
                return splitMix64(seed + fixedRandom);
            } else {
                return splitMix64(std::hash<Type>{}(value) + fixedRandom);
            }
        }

    private:
        inline static const uint64_t fixedRandom =
            static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
    };

    template <typename KeyType, typename ValueType, typename HashFunction = CustomHash<KeyType>>
    class HashMap {
    public:
        class Entry {
        public:
            KeyType key;
            ValueType value;
            uint32_t tag = 0;
        };

    private:
        static constexpr uint32_t DISTANCE_MASK = 0x00FFFFFFU;
        static constexpr uint32_t EPOCH_STEP = 0x01000000U;
        static constexpr uint32_t EPOCH_LIMIT = 0xFF000000U;

        size_t capacityValue;
        size_t maskValue;
        uint32_t shiftValue;
        size_t sizeValue;
        uint32_t epochTag;
        core::FastVector<Entry> table;
        HashFunction hasher;

        inline size_t bucketIndex(const KeyType& key) const {
            if constexpr (std::is_same_v<HashFunction, CustomHash<KeyType>>) {
                return static_cast<size_t>(static_cast<uint64_t>(hasher(key)) >> shiftValue);
            } else {
                return static_cast<size_t>(
                    (static_cast<uint64_t>(hasher(key)) * 0x9e3779b97f4a7c15ULL) >> shiftValue
                );
            }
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

        void pushDisplaced(size_t position, KeyType key, ValueType value, uint32_t probeTag) {
            while (table[position].tag >= epochTag) {
                if (table[position].tag < probeTag) {
                    std::swap(key, table[position].key);
                    std::swap(value, table[position].value);
                    uint32_t displacedTag = table[position].tag;
                    table[position].tag = probeTag;
                    probeTag = epochTag | (displacedTag & DISTANCE_MASK);
                }
                position = (position + 1) & maskValue;
                ++probeTag;
            }
            table[position].key = std::move(key);
            table[position].value = std::move(value);
            table[position].tag = probeTag;
        }

        template <typename KeyArgument>
        size_t findOrInsertSlot(KeyArgument&& key) {
            if ((sizeValue + 1) * 2 > capacityValue) {
                rehash(capacityValue << 1);
            }

            size_t position = bucketIndex(key);
            uint32_t probeTag = epochTag;

            while (true) {
                uint32_t entryTag = table[position].tag;
                if (entryTag < epochTag) {
                    table[position].key = std::forward<KeyArgument>(key);
                    table[position].value = ValueType();
                    table[position].tag = probeTag;
                    ++sizeValue;
                    return position;
                }
                if (table[position].key == key) {
                    return position;
                }
                if (entryTag < probeTag) {
                    KeyType displacedKey = std::move(table[position].key);
                    ValueType displacedValue = std::move(table[position].value);
                    table[position].key = std::forward<KeyArgument>(key);
                    table[position].value = ValueType();
                    table[position].tag = probeTag;
                    probeTag = epochTag | (entryTag & DISTANCE_MASK);
                    ++sizeValue;
                    pushDisplaced(
                        (position + 1) & maskValue,
                        std::move(displacedKey),
                        std::move(displacedValue),
                        probeTag + 1
                    );
                    return position;
                }
                position = (position + 1) & maskValue;
                ++probeTag;
            }
        }

        void rehash(size_t newCapacity) {
            size_t oldCapacity = capacityValue;
            uint32_t oldEpochTag = epochTag;
            core::FastVector<Entry> oldTable = std::move(table);

            setCapacityMetrics(newCapacity);
            table.assign(capacityValue, Entry());
            epochTag = EPOCH_STEP;
            sizeValue = 0;

            for (size_t index = 0; index < oldCapacity; ++index) {
                if ((oldTable[index].tag & ~DISTANCE_MASK) == oldEpochTag) {
                    size_t position = bucketIndex(oldTable[index].key);
                    pushDisplaced(
                        position,
                        std::move(oldTable[index].key),
                        std::move(oldTable[index].value),
                        epochTag
                    );
                    ++sizeValue;
                }
            }
        }

        size_t findIndex(const KeyType& key) const {
            MAISTRIE_ASSERT(capacityValue > 0);
            size_t position = bucketIndex(key);
            uint32_t probeTag = epochTag;

            while (table[position].tag >= probeTag) {
                if (table[position].key == key) {
                    return position;
                }
                position = (position + 1) & maskValue;
                ++probeTag;
            }

            return capacityValue;
        }

    public:
        HashMap(size_t initialCapacity = 16) : sizeValue(0), epochTag(EPOCH_STEP) {
            setCapacityMetrics(initialCapacity);
            table.resize(capacityValue);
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

            size_t next = (position + 1) & maskValue;
            while (table[next].tag > epochTag) {
                table[position].key = std::move(table[next].key);
                table[position].value = std::move(table[next].value);
                table[position].tag = table[next].tag - 1;
                position = next;
                next = (position + 1) & maskValue;
            }

            table[position].tag = 0;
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
            if (MAISTRIE_UNLIKELY(epochTag == EPOCH_LIMIT)) {
                for (size_t index = 0; index < capacityValue; ++index) {
                    table[index].tag = 0;
                }
                epochTag = EPOCH_STEP;
            } else {
                epochTag += EPOCH_STEP;
            }
        }
    };

} // namespace container
} // namespace maistrie

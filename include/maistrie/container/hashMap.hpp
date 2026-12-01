#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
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

        template <typename Type> class IsPair : public std::false_type {
          public:
        };

        template <typename Type1, typename Type2>
        class IsPair<std::pair<Type1, Type2>> : public std::true_type {
          public:
        };

        template <typename Type> class CustomHash {
          public:
            static uint64_t splitMix64(uint64_t value) {
                value += 0x9e3779b97f4a7c15;
                value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9;
                value = (value ^ (value >> 27)) * 0x94d049bb133111eb;
                return value ^ (value >> 31);
            }

            size_t operator()(const Type& value) const {
                static const uint64_t fixedRandom =
                    std::chrono::steady_clock::now().time_since_epoch().count();

                if constexpr (IsPair<Type>::value) {
                    size_t seed = std::hash<typename Type::first_type>{}(value.first);
                    seed ^= std::hash<typename Type::second_type>{}(value.second) + 0x9e3779b9 +
                        (seed << 6) + (seed >> 2);
                    return splitMix64(seed + fixedRandom);
                } else {
                    return splitMix64(std::hash<Type>{}(value) + fixedRandom);
                }
            }
        };

        template <typename KeyType, typename ValueType, typename HashFunction = CustomHash<KeyType>>
        class HashMap {
          public:
            class Entry {
              public:
                KeyType key;
                ValueType value;
                uint32_t version = 0;
                uint32_t distance = 0;
            };

          private:
            size_t capacityValue;
            size_t maskValue;
            uint32_t shiftValue;
            size_t sizeValue;
            uint32_t currentEpoch;
            core::FastVector<Entry> table;
            HashFunction hasher;

            inline size_t bucketIndex(const KeyType& key) const {
                return static_cast<size_t>(
                    (static_cast<uint64_t>(hasher(key)) * 0x9e3779b97f4a7c15ULL) >> shiftValue);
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

            void pushDisplaced(size_t position, KeyType key, ValueType value, uint32_t dist) {
                while (table[position].version == currentEpoch) {
                    if (table[position].distance < dist) {
                        std::swap(key, table[position].key);
                        std::swap(value, table[position].value);
                        std::swap(dist, table[position].distance);
                    }
                    position = (position + 1) & maskValue;
                    ++dist;
                }
                table[position].key = std::move(key);
                table[position].value = std::move(value);
                table[position].version = currentEpoch;
                table[position].distance = dist;
            }

            template <typename KeyArgument> size_t findOrInsertSlot(KeyArgument&& key) {
                if ((sizeValue + 1) * 2 > capacityValue) {
                    rehash(capacityValue << 1);
                }

                size_t position = bucketIndex(key);
                uint32_t dist = 0;

                while (true) {
                    if (table[position].version != currentEpoch) {
                        table[position].key = std::forward<KeyArgument>(key);
                        table[position].value = ValueType();
                        table[position].version = currentEpoch;
                        table[position].distance = dist;
                        ++sizeValue;
                        return position;
                    }
                    if (table[position].key == key) {
                        return position;
                    }
                    if (table[position].distance < dist) {
                        KeyType displacedKey = std::move(table[position].key);
                        ValueType displacedValue = std::move(table[position].value);
                        uint32_t displacedDist = table[position].distance;
                        table[position].key = std::forward<KeyArgument>(key);
                        table[position].value = ValueType();
                        table[position].distance = dist;
                        ++sizeValue;
                        pushDisplaced((position + 1) & maskValue, std::move(displacedKey),
                                      std::move(displacedValue), displacedDist + 1);
                        return position;
                    }
                    position = (position + 1) & maskValue;
                    ++dist;
                }
            }

            void rehash(size_t newCapacity) {
                size_t oldCapacity = capacityValue;
                uint32_t oldEpoch = currentEpoch;
                core::FastVector<Entry> oldTable = std::move(table);

                setCapacityMetrics(newCapacity);
                table.assign(capacityValue, Entry());
                currentEpoch = 1;
                sizeValue = 0;

                for (size_t index = 0; index < oldCapacity; ++index) {
                    if (oldTable[index].version == oldEpoch) {
                        size_t position = bucketIndex(oldTable[index].key);
                        pushDisplaced(position, std::move(oldTable[index].key),
                                      std::move(oldTable[index].value), 0);
                        ++sizeValue;
                    }
                }
            }

            size_t findIndex(const KeyType& key) const {
                MAISTRIE_ASSERT(capacityValue > 0);
                size_t position = bucketIndex(key);
                uint32_t dist = 0;

                while (table[position].version == currentEpoch &&
                       table[position].distance >= dist) {
                    if (table[position].key == key) {
                        return position;
                    }
                    position = (position + 1) & maskValue;
                    ++dist;
                }

                return capacityValue;
            }

          public:
            HashMap(size_t initialCapacity = 16) : sizeValue(0), currentEpoch(1) {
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
                while (table[next].version == currentEpoch && table[next].distance > 0) {
                    table[position].key = std::move(table[next].key);
                    table[position].value = std::move(table[next].value);
                    table[position].distance = table[next].distance - 1;
                    position = next;
                    next = (position + 1) & maskValue;
                }

                table[position].version = 0;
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
                ++currentEpoch;
                if (MAISTRIE_UNLIKELY(currentEpoch == 0)) {
                    for (size_t index = 0; index < capacityValue; ++index) {
                        table[index].version = 0;
                    }
                    currentEpoch = 1;
                }
            }
        };

    } // namespace container
} // namespace maistrie

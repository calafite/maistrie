#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "../maths/bits.hpp"
#include <array>
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace maistrie {
namespace container {

    template <typename KeyType, typename ValueType>
    class RadixHeap {
    public:
        static_assert(std::is_unsigned_v<KeyType>);

        using Entry = std::pair<KeyType, ValueType>;

    private:
        static constexpr size_t KEY_BITS = sizeof(KeyType) * 8;

        std::array<core::FastVector<Entry>, KEY_BITS + 1> buckets;
        KeyType lastValue = 0;
        size_t sizeValue = 0;

        inline size_t bucketIndex(KeyType key) const noexcept {
            return KEY_BITS
                - static_cast<size_t>(
                       mathematics::countLeadingZeros(static_cast<KeyType>(key ^ lastValue))
                );
        }

        void pull() {
            MAISTRIE_ASSERT(sizeValue > 0);
            if (!buckets[0].empty()) {
                return;
            }

            size_t source = 1;
            while (buckets[source].empty()) {
                ++source;
            }

            core::FastVector<Entry>& bucket = buckets[source];
            KeyType minimum = bucket[0].first;
            for (size_t index = 1; index < bucket.size(); ++index) {
                if (bucket[index].first < minimum) {
                    minimum = bucket[index].first;
                }
            }
            lastValue = minimum;

            for (size_t index = 0; index < bucket.size(); ++index) {
                KeyType key = bucket[index].first;
                buckets[bucketIndex(key)].pushBack(std::move(bucket[index]));
            }
            bucket.clear();
        }

    public:
        RadixHeap() = default;

        void push(KeyType key, const ValueType& value) {
            MAISTRIE_ASSERT(key >= lastValue);
            buckets[bucketIndex(key)].emplaceBack(key, value);
            ++sizeValue;
        }

        void push(KeyType key, ValueType&& value) {
            MAISTRIE_ASSERT(key >= lastValue);
            buckets[bucketIndex(key)].emplaceBack(key, std::move(value));
            ++sizeValue;
        }

        template <typename... Arguments>
        void emplace(KeyType key, Arguments&&... arguments) {
            MAISTRIE_ASSERT(key >= lastValue);
            buckets[bucketIndex(key)].emplaceBack(
                std::piecewise_construct,
                std::forward_as_tuple(key),
                std::forward_as_tuple(std::forward<Arguments>(arguments)...)
            );
            ++sizeValue;
        }

        Entry pop() {
            pull();
            Entry result = std::move(buckets[0].back());
            buckets[0].popBack();
            --sizeValue;
            return result;
        }

        const Entry& top() {
            pull();
            return buckets[0].back();
        }

        bool empty() const noexcept {
            return sizeValue == 0;
        }

        size_t size() const noexcept {
            return sizeValue;
        }

        void clear() {
            for (core::FastVector<Entry>& bucket : buckets) {
                bucket.clear();
            }
            lastValue = 0;
            sizeValue = 0;
        }
    };

} // namespace container
} // namespace maistrie

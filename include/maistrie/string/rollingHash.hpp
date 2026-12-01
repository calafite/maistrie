#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace maistrie {
    namespace string {

        class RollingHash {
          private:
            static constexpr uint64_t MOD = (1ULL << 61) - 1ULL;

            static inline uint64_t base = 0;
            static inline core::FastVector<uint64_t> powers;

            core::FastVector<uint64_t> hashes;

            static inline uint64_t mulMod(uint64_t left, uint64_t right) noexcept {
                unsigned __int128 product = static_cast<unsigned __int128>(left) * right;
                uint64_t sum =
                    static_cast<uint64_t>(product & MOD) + static_cast<uint64_t>(product >> 61);
                return sum >= MOD ? sum - MOD : sum;
            }

            static inline uint64_t addMod(uint64_t left, uint64_t right) noexcept {
                uint64_t sum = left + right;
                return sum >= MOD ? sum - MOD : sum;
            }

            static inline uint64_t subMod(uint64_t left, uint64_t right) noexcept {
                return left >= right ? left - right : left + MOD - right;
            }

            template <typename ElementType>
            static inline uint64_t mapElement(const ElementType& element) noexcept {
                if constexpr (sizeof(ElementType) == 1) {
                    return static_cast<uint64_t>(static_cast<uint8_t>(element)) + 1ULL;
                } else if constexpr (std::is_signed_v<ElementType>) {
                    if (element >= 0) {
                        uint64_t unsignedValue = static_cast<uint64_t>(element);
                        if (unsignedValue < MOD - 1) {
                            return unsignedValue + 1ULL;
                        }
                        return (unsignedValue % (MOD - 1)) + 1ULL;
                    }
                    using UnsignedType = std::make_unsigned_t<ElementType>;
                    UnsignedType absValue =
                        static_cast<UnsignedType>(0) - static_cast<UnsignedType>(element);
                    uint64_t magnitude = static_cast<uint64_t>(absValue % (MOD - 1));
                    return (magnitude == 0 ? 0ULL : (MOD - 1) - magnitude) + 1ULL;
                } else {
                    uint64_t unsignedValue = static_cast<uint64_t>(element);
                    if (unsignedValue < MOD - 1) {
                        return unsignedValue + 1ULL;
                    }
                    return (unsignedValue % (MOD - 1)) + 1ULL;
                }
            }

            static void initializeBases() {
                if (base != 0) {
                    return;
                }

                uint64_t timeSeed = static_cast<uint64_t>(
                    std::chrono::steady_clock::now().time_since_epoch().count());
                auto splitMix64 = [](uint64_t state) {
                    state += 0x9e3779b97f4a7c15ULL;
                    state = (state ^ (state >> 30)) * 0xbf58476d1ce4e5b9ULL;
                    state = (state ^ (state >> 27)) * 0x94d049bb133111ebULL;
                    return state ^ (state >> 31);
                };

                constexpr uint64_t span = MOD - 258ULL;
                uint64_t candidate = splitMix64(timeSeed) & MOD;
                if (candidate >= span) {
                    candidate -= span;
                }
                base = candidate + 257ULL;

                powers.pushBack(1ULL);
            }

            static void ensurePowers(size_t sizeValue) {
                while (powers.size() <= sizeValue) {
                    powers.pushBack(mulMod(powers.back(), base));
                }
            }

          public:
            RollingHash() = default;

            template <typename Container> explicit RollingHash(const Container& sequence) {
                initializeBases();
                size_t sizeValue = sequence.size();
                ensurePowers(sizeValue);

                hashes.reserve(sizeValue + 1);
                hashes.pushBack(0);

                uint64_t currentHash = 0;
                for (size_t index = 0; index < sizeValue; ++index) {
                    uint64_t mapped = mapElement(sequence[index]);
                    currentHash = addMod(mulMod(currentHash, base), mapped);
                    hashes.pushBack(currentHash);
                }
            }

            [[nodiscard]] inline uint64_t query(size_t left, size_t right) const {
                MAISTRIE_ASSERT(left <= right);
                MAISTRIE_ASSERT(right < hashes.size() - 1);

                return subMod(hashes[right + 1], mulMod(hashes[left], powers[right - left + 1]));
            }

            [[nodiscard]] inline uint64_t queryAll() const {
                if (hashes.size() <= 1) {
                    return 0;
                }
                return query(0, hashes.size() - 2);
            }

            [[nodiscard]] inline size_t size() const {
                return hashes.empty() ? 0 : hashes.size() - 1;
            }

            static uint64_t combine(uint64_t leftHash, uint64_t rightHash, size_t rightLength) {
                initializeBases();
                ensurePowers(rightLength);

                return addMod(mulMod(leftHash, powers[rightLength]), rightHash);
            }
        };

    } // namespace string
} // namespace maistrie

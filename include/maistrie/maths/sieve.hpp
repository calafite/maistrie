#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "bits.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <type_traits>

namespace maistrie {
namespace mathematics {

    template <typename Type = int>
    class Sieve {
    public:
        static_assert(
            std::is_integral_v<Type> && std::is_signed_v<Type> && sizeof(Type) >= 4,
            "Type must be a signed integer of at least 32 bits"
        );

    private:
        static constexpr Type LARGE_LIMIT = Type(1) << 20;
        static constexpr size_t BLOCK_SIZE = size_t(1) << 18;

        Type limit;
        core::FastVector<uint64_t> compositeBits;
        core::FastVector<int> primes;

        void markBlocked() {
            uint64_t limitValue = static_cast<uint64_t>(limit);
            uint64_t squareRoot =
                static_cast<uint64_t>(std::sqrt(static_cast<long double>(limitValue)));
            while (squareRoot > limitValue / squareRoot) {
                --squareRoot;
            }
            while (squareRoot + 1 <= limitValue / (squareRoot + 1)) {
                ++squareRoot;
            }

            core::FastVector<uint8_t> baseComposite((squareRoot >> 1) + 1, uint8_t(0));
            core::FastVector<Type> sievingPrimes;
            for (uint64_t candidate = 3; candidate <= squareRoot; candidate += 2) {
                if (baseComposite[candidate >> 1] == 0) {
                    sievingPrimes.pushBack(static_cast<Type>(candidate));
                    for (uint64_t multiple = candidate * candidate; multiple <= squareRoot;
                         multiple += candidate << 1) {
                        baseComposite[multiple >> 1] = 1;
                    }
                }
            }

            core::FastVector<size_t> nextComposite(sievingPrimes.size());
            for (size_t primeIndex = 0; primeIndex < sievingPrimes.size(); ++primeIndex) {
                uint64_t prime = static_cast<uint64_t>(sievingPrimes[primeIndex]);
                nextComposite[primeIndex] = static_cast<size_t>((prime * prime) >> 1);
            }

            size_t maxHalf = static_cast<size_t>(limit >> 1);
            for (size_t blockBegin = 1; blockBegin <= maxHalf; blockBegin += BLOCK_SIZE) {
                size_t blockEnd = std::min(blockBegin + BLOCK_SIZE, maxHalf + 1);
                for (size_t primeIndex = 0; primeIndex < sievingPrimes.size(); ++primeIndex) {
                    size_t half = nextComposite[primeIndex];
                    if (half >= blockEnd) {
                        continue;
                    }
                    size_t step = static_cast<size_t>(sievingPrimes[primeIndex]);
                    do {
                        compositeBits[half >> 6] |= uint64_t(1) << (half & 63);
                        half += step;
                    } while (half < blockEnd);
                    nextComposite[primeIndex] = half;
                }
            }
        }

    public:
        Sieve(Type limit) :
            limit(limit < 0 ? 0 : limit),
            compositeBits(((static_cast<size_t>(this->limit) >> 1) + 64) >> 6, 0) {
            if (!compositeBits.empty()) {
                compositeBits[0] |= 1ULL;
            }

            if (this->limit < LARGE_LIMIT) {
                for (Type prime = 3; static_cast<long long>(prime) * prime <= this->limit;
                     prime += 2) {
                    size_t halfPrime = static_cast<size_t>(prime >> 1);
                    if ((compositeBits[halfPrime >> 6] & (1ULL << (halfPrime & 63))) == 0) {
                        long long step = static_cast<long long>(prime) * 2;
                        for (long long multiple = static_cast<long long>(prime) * prime;
                             multiple <= this->limit;
                             multiple += step) {
                            size_t half = static_cast<size_t>(multiple >> 1);
                            compositeBits[half >> 6] |= (1ULL << (half & 63));
                        }
                    }
                }
            } else {
                markBlocked();
            }

            if (this->limit >= 2) {
                primes.reserve(static_cast<size_t>(this->limit / std::log(this->limit) * 1.2) + 16);
                primes.pushBack(2);

                size_t maxOddHalf = static_cast<size_t>((this->limit - 1) >> 1);
                size_t lastWord = maxOddHalf >> 6;
                uint64_t lastMask = (~0ULL) >> (63 - (maxOddHalf & 63));

                for (size_t wordIndex = 0; wordIndex <= lastWord; ++wordIndex) {
                    uint64_t freeBits = ~compositeBits[wordIndex];
                    if (wordIndex == lastWord) {
                        freeBits &= lastMask;
                    }
                    int base = static_cast<int>(wordIndex << 7);
                    while (freeBits != 0) {
                        int bit = countTrailingZeros(freeBits);
                        primes.pushBack(base + (bit << 1) + 1);
                        freeBits &= freeBits - 1;
                    }
                }
            }
        }

        bool query(Type number) const {
            if (number < 2 || number > limit) {
                return false;
            }
            if (number == 2) {
                return true;
            }
            if ((number & 1) == 0) {
                return false;
            }
            size_t half = static_cast<size_t>(number >> 1);
            return (compositeBits[half >> 6] & (1ULL << (half & 63))) == 0;
        }

        Type count(Type number) const {
            number = std::min(limit, number);
            if (number < 2) {
                return 0;
            }
            return static_cast<Type>(
                std::upper_bound(primes.begin(), primes.end(), static_cast<int>(number))
                - primes.begin()
            );
        }

        const core::FastVector<int>& getPrimes() const noexcept {
            return primes;
        }
    };

} // namespace mathematics
} // namespace maistrie

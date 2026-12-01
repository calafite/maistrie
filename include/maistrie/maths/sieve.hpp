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

        template <typename Type = int> class Sieve {
          public:
            static_assert(std::is_integral_v<Type> && std::is_signed_v<Type> && sizeof(Type) >= 4,
                          "Type must be a signed integer of at least 32 bits");

          private:
            Type limit;
            core::FastVector<uint64_t> compositeBits;
            core::FastVector<int> primes;

          public:
            Sieve(Type limit)
                : limit(limit < 0 ? 0 : limit),
                  compositeBits(((static_cast<size_t>(this->limit) >> 1) + 64) >> 6, 0) {
                if (!compositeBits.empty()) {
                    compositeBits[0] |= 1ULL;
                }

                for (Type prime = 3; static_cast<long long>(prime) * prime <= this->limit;
                     prime += 2) {
                    size_t halfPrime = static_cast<size_t>(prime >> 1);
                    if ((compositeBits[halfPrime >> 6] & (1ULL << (halfPrime & 63))) == 0) {
                        long long step = static_cast<long long>(prime) * 2;
                        for (long long multiple = static_cast<long long>(prime) * prime;
                             multiple <= this->limit; multiple += step) {
                            size_t half = static_cast<size_t>(multiple >> 1);
                            compositeBits[half >> 6] |= (1ULL << (half & 63));
                        }
                    }
                }

                if (this->limit >= 2) {
                    primes.reserve(static_cast<size_t>(this->limit / std::log(this->limit) * 1.2) +
                                   16);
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
                    std::upper_bound(primes.begin(), primes.end(), static_cast<int>(number)) -
                    primes.begin());
            }

            const core::FastVector<int>& getPrimes() const noexcept {
                return primes;
            }
        };

    } // namespace mathematics
} // namespace maistrie

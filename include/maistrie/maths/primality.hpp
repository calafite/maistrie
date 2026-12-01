#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "bits.hpp"
#include <algorithm>
#include <cstdint>
#include <utility>

namespace maistrie {
    namespace mathematics {

        class Montgomery64 {
          private:
            uint64_t modValue;
            uint64_t modInvValue;
            uint64_t r2Value;
            uint64_t oneValue;

          public:
            explicit Montgomery64(uint64_t mod) noexcept : modValue(mod) {
                MAISTRIE_ASSERT(mod > 1ULL && (mod & 1ULL) == 1ULL);
                uint64_t inv = 1ULL;
                for (int step = 0; step < 6; ++step) {
                    inv *= 2ULL - mod * inv;
                }
                modInvValue = inv;
                uint64_t r1 = (0ULL - mod) % mod;
                oneValue = r1;
                r2Value = static_cast<uint64_t>((static_cast<unsigned __int128>(r1) * r1) % mod);
            }

            [[nodiscard]] uint64_t mod() const noexcept {
                return modValue;
            }

            [[nodiscard]] uint64_t one() const noexcept {
                return oneValue;
            }

            [[nodiscard]] uint64_t reduce(unsigned __int128 product) const noexcept {
                uint64_t tHi = static_cast<uint64_t>(product >> 64);
                uint64_t m = static_cast<uint64_t>(product) * modInvValue;
                uint64_t pHi =
                    static_cast<uint64_t>((static_cast<unsigned __int128>(m) * modValue) >> 64);
                uint64_t diff = tHi - pHi;
                return tHi < pHi ? diff + modValue : diff;
            }

            [[nodiscard]] uint64_t toMontgomery(uint64_t value) const noexcept {
                uint64_t normalized = value >= modValue ? value % modValue : value;
                return reduce(static_cast<unsigned __int128>(normalized) * r2Value);
            }

            [[nodiscard]] uint64_t fromMontgomery(uint64_t value) const noexcept {
                return reduce(value);
            }

            [[nodiscard]] uint64_t add(uint64_t left, uint64_t right) const noexcept {
                uint64_t complement = modValue - right;
                return left >= complement ? left - complement : left + right;
            }

            [[nodiscard]] uint64_t sub(uint64_t left, uint64_t right) const noexcept {
                return left >= right ? left - right : modValue - right + left;
            }

            [[nodiscard]] uint64_t mul(uint64_t left, uint64_t right) const noexcept {
                return reduce(static_cast<unsigned __int128>(left) * right);
            }

            [[nodiscard]] uint64_t pow(uint64_t base, uint64_t exponent) const noexcept {
                uint64_t result = oneValue;
                while (exponent > 0ULL) {
                    if (exponent & 1ULL) {
                        result = mul(result, base);
                    }
                    base = mul(base, base);
                    exponent >>= 1;
                }
                return result;
            }
        };

        [[nodiscard]] inline uint64_t binaryGcd(uint64_t first, uint64_t second) noexcept {
            if (first == 0ULL) {
                return second;
            }
            if (second == 0ULL) {
                return first;
            }
            int shift = countTrailingZeros(first | second);
            first >>= countTrailingZeros(first);
            while (second != 0ULL) {
                second >>= countTrailingZeros(second);
                if (first > second) {
                    std::swap(first, second);
                }
                second -= first;
            }
            return first << shift;
        }

        [[nodiscard]] inline bool isPrime(uint64_t number) noexcept {
            if (number < 2ULL) {
                return false;
            }
            static constexpr uint64_t smallPrimes[] = {2ULL,  3ULL,  5ULL,  7ULL,  11ULL, 13ULL,
                                                       17ULL, 19ULL, 23ULL, 29ULL, 31ULL, 37ULL};
            for (uint64_t prime : smallPrimes) {
                if (number == prime) {
                    return true;
                }
                if (number % prime == 0ULL) {
                    return false;
                }
            }
            if (number < 41ULL * 41ULL) {
                return true;
            }

            uint64_t oddPart = number - 1ULL;
            int twoPower = countTrailingZeros(oddPart);
            oddPart >>= twoPower;

            Montgomery64 mont(number);
            uint64_t montOne = mont.one();
            uint64_t montNegOne = number - montOne;

            static constexpr uint64_t witnesses[] = {2ULL,      325ULL,     9375ULL,      28178ULL,
                                                     450775ULL, 9780504ULL, 1795265022ULL};
            for (uint64_t witness : witnesses) {
                uint64_t base = witness >= number ? witness % number : witness;
                if (base == 0ULL) {
                    continue;
                }
                uint64_t current = mont.pow(mont.toMontgomery(base), oddPart);
                if (current == montOne || current == montNegOne) {
                    continue;
                }
                bool composite = true;
                for (int round = 1; round < twoPower; ++round) {
                    current = mont.mul(current, current);
                    if (current == montNegOne) {
                        composite = false;
                        break;
                    }
                }
                if (composite) {
                    return false;
                }
            }
            return true;
        }

        [[nodiscard]] inline uint64_t findFactor(uint64_t number) noexcept {
            if (number <= 1ULL) {
                return number;
            }
            if ((number & 1ULL) == 0ULL) {
                return 2ULL;
            }
            static constexpr uint64_t smallPrimes[] = {3ULL,  5ULL,  7ULL,  11ULL, 13ULL, 17ULL,
                                                       19ULL, 23ULL, 29ULL, 31ULL, 37ULL};
            for (uint64_t prime : smallPrimes) {
                if (number % prime == 0ULL) {
                    return prime;
                }
            }
            if (isPrime(number)) {
                return number;
            }

            Montgomery64 mont(number);
            for (uint64_t seed = 1ULL;; ++seed) {
                uint64_t constant = mont.toMontgomery(seed);
                uint64_t tortoise = mont.toMontgomery(seed + 1ULL);
                uint64_t hare = tortoise;
                uint64_t savedHare = hare;
                uint64_t gcdValue = 1ULL;
                uint64_t powerLimit = 1ULL;
                uint64_t batchProduct = mont.one();

                while (gcdValue == 1ULL) {
                    tortoise = hare;
                    for (uint64_t step = 0ULL; step < powerLimit; ++step) {
                        hare = mont.add(mont.mul(hare, hare), constant);
                    }
                    uint64_t stepsDone = 0ULL;
                    while (stepsDone < powerLimit && gcdValue == 1ULL) {
                        savedHare = hare;
                        uint64_t batchSize = std::min<uint64_t>(128ULL, powerLimit - stepsDone);
                        for (uint64_t step = 0ULL; step < batchSize; ++step) {
                            hare = mont.add(mont.mul(hare, hare), constant);
                            uint64_t diff = tortoise >= hare ? tortoise - hare : hare - tortoise;
                            batchProduct = mont.mul(batchProduct, diff);
                        }
                        gcdValue = binaryGcd(mont.fromMontgomery(batchProduct), number);
                        stepsDone += 128ULL;
                    }
                    powerLimit <<= 1;
                }

                if (gcdValue == number) {
                    do {
                        savedHare = mont.add(mont.mul(savedHare, savedHare), constant);
                        uint64_t diff =
                            tortoise >= savedHare ? tortoise - savedHare : savedHare - tortoise;
                        gcdValue = binaryGcd(mont.fromMontgomery(diff), number);
                    } while (gcdValue == 1ULL);
                }

                if (gcdValue != number) {
                    return gcdValue;
                }
            }
        }

        [[nodiscard]] inline core::FastVector<std::pair<uint64_t, int>> factorize(uint64_t number) {
            core::FastVector<std::pair<uint64_t, int>> result;
            if (number <= 1ULL) {
                return result;
            }

            core::FastVector<uint64_t> primeFactors;
            while ((number & 1ULL) == 0ULL) {
                primeFactors.pushBack(2ULL);
                number >>= 1;
            }

            if (number > 1ULL) {
                core::FastVector<uint64_t> pending;
                pending.pushBack(number);
                while (!pending.empty()) {
                    uint64_t current = pending.back();
                    pending.popBack();
                    if (current <= 1ULL) {
                        continue;
                    }
                    if (isPrime(current)) {
                        primeFactors.pushBack(current);
                        continue;
                    }
                    uint64_t divisor = findFactor(current);
                    pending.pushBack(divisor);
                    pending.pushBack(current / divisor);
                }
            }

            primeFactors.sort();
            for (size_t index = 0; index < primeFactors.size();) {
                size_t nextIndex = index + 1;
                while (nextIndex < primeFactors.size() &&
                       primeFactors[nextIndex] == primeFactors[index]) {
                    ++nextIndex;
                }
                result.emplaceBack(primeFactors[index], static_cast<int>(nextIndex - index));
                index = nextIndex;
            }
            return result;
        }

    } // namespace mathematics
} // namespace maistrie

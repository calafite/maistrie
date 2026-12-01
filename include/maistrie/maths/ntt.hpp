#pragma once

#include "../core/fastVector.hpp"
#include "mint.hpp"

#include "../core/assert.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace maistrie {
    namespace mathematics {

        constexpr uint32_t getPrimitiveRoot(uint32_t modulus) {
            if (modulus == 2)
                return 1;
            if (modulus == 167772161)
                return 3;
            if (modulus == 469762049)
                return 3;
            if (modulus == 754974721)
                return 11;
            if (modulus == 998244353)
                return 3;

            uint32_t divisors[20] = {};
            uint32_t count = 0;
            uint32_t x = modulus - 1;

            for (uint32_t i = 2; i * i <= x; ++i) {
                if (x % i == 0) {
                    divisors[count++] = i;
                    while (x % i == 0)
                        x /= i;
                }
            }
            if (x > 1)
                divisors[count++] = x;

            for (uint32_t g = 2;; ++g) {
                bool valid = true;
                for (uint32_t i = 0; i < count; ++i) {
                    uint64_t base = g;
                    uint64_t exponent = (modulus - 1) / divisors[i];
                    uint64_t result = 1;

                    while (exponent > 0) {
                        if (exponent & 1)
                            result = (result * base) % modulus;
                        base = (base * base) % modulus;
                        exponent >>= 1;
                    }
                    if (result == 1) {
                        valid = false;
                        break;
                    }
                }
                if (valid)
                    return g;
            }
        }

        template <uint32_t Mod> class NTTRoots {
          public:
            static inline core::FastVector<Modular<Mod>> roots;

            static void ensureCapacity(size_t capacity) {
                if (roots.empty()) {
                    roots.assign(2, Modular<Mod>(1));
                }
                if (roots.size() >= capacity)
                    return;

                constexpr uint32_t g = getPrimitiveRoot(Mod);

                while (roots.size() < capacity) {
                    size_t length = roots.size();
                    Modular<Mod> wRoot = Modular<Mod>(g).power((Mod - 1) / (length << 1));
                    roots.resize(length << 1);

                    for (size_t index = 0; index < length; ++index) {
                        roots[length + index] =
                            (index == 0) ? Modular<Mod>(1) : roots[length + index - 1] * wRoot;
                    }
                }
            }
        };

        template <uint32_t Mod>
        inline void fastNumberTheoreticTransform(core::FastVector<Modular<Mod>>& sequence,
                                                 bool invert) {
            size_t sizeValue = sequence.size();
            MAISTRIE_ASSERT((sizeValue & (sizeValue - 1)) == 0 && "Size must be a power of 2.");

            for (size_t index = 1, j = 0; index < sizeValue; ++index) {
                size_t bit = sizeValue >> 1;
                for (; j & bit; bit >>= 1) {
                    j ^= bit;
                }
                j ^= bit;
                if (index < j) {
                    std::swap(sequence[index], sequence[j]);
                }
            }

            NTTRoots<Mod>::ensureCapacity(sizeValue);
            const auto* rootsData = NTTRoots<Mod>::roots.data();

            for (size_t length = 1; length < sizeValue; length <<= 1) {
                for (size_t index = 0; index < sizeValue; index += (length << 1)) {
                    for (size_t j = 0; j < length; ++j) {
                        Modular<Mod> u = sequence[index + j];
                        Modular<Mod> v = sequence[index + j + length] * rootsData[length + j];
                        sequence[index + j] = u + v;
                        sequence[index + j + length] = u - v;
                    }
                }
            }

            if (invert) {
                std::reverse(sequence.begin() + 1, sequence.end());
                Modular<Mod> inverseSize = Modular<Mod>(sizeValue).inverse();
                for (size_t index = 0; index < sizeValue; ++index) {
                    sequence[index] *= inverseSize;
                }
            }
        }

        template <uint32_t Mod>
        core::FastVector<Modular<Mod>> multiply(const core::FastVector<Modular<Mod>>& first,
                                                const core::FastVector<Modular<Mod>>& second) {
            if (first.empty() || second.empty()) {
                return {};
            }

            size_t resultSize = first.size() + second.size() - 1;
            size_t sizeValue = 1;

            while (sizeValue < resultSize) {
                sizeValue <<= 1;
            }

            core::FastVector<Modular<Mod>> a = first;
            a.resize(sizeValue);
            core::FastVector<Modular<Mod>> b = second;
            b.resize(sizeValue);

            fastNumberTheoreticTransform(a, false);
            fastNumberTheoreticTransform(b, false);

            for (size_t index = 0; index < sizeValue; ++index) {
                a[index] *= b[index];
            }

            fastNumberTheoreticTransform(a, true);
            a.resize(resultSize);
            return a;
        }

    } // namespace mathematics
} // namespace maistrie

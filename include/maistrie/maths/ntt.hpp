#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "bits.hpp"
#include "mint.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace maistrie {
    namespace mathematics {

        constexpr uint32_t getPrimitiveRoot(uint32_t modulus) {
            if (modulus == 2) {
                return 1;
            }
            if (modulus == 167772161) {
                return 3;
            }
            if (modulus == 469762049) {
                return 3;
            }
            if (modulus == 754974721) {
                return 11;
            }
            if (modulus == 998244353) {
                return 3;
            }

            uint32_t divisors[20] = {};
            uint32_t count = 0;
            uint32_t remainder = modulus - 1;

            for (uint32_t divisor = 2; divisor * divisor <= remainder; ++divisor) {
                if (remainder % divisor == 0) {
                    divisors[count++] = divisor;
                    while (remainder % divisor == 0) {
                        remainder /= divisor;
                    }
                }
            }
            if (remainder > 1) {
                divisors[count++] = remainder;
            }

            for (uint32_t candidate = 2;; ++candidate) {
                bool valid = true;
                for (uint32_t index = 0; index < count; ++index) {
                    uint64_t base = candidate;
                    uint64_t exponent = (modulus - 1) / divisors[index];
                    uint64_t result = 1;

                    while (exponent > 0) {
                        if (exponent & 1) {
                            result = (result * base) % modulus;
                        }
                        base = (base * base) % modulus;
                        exponent >>= 1;
                    }
                    if (result == 1) {
                        valid = false;
                        break;
                    }
                }
                if (valid) {
                    return candidate;
                }
            }
        }

        template <uint32_t Mod> class NTTRoots {
          public:
            static_assert(Mod > 2 && (Mod & 1) == 1 && Mod < 0x80000000U,
                          "NTTRoots requires an odd modulus in (2, 2^31)");

          private:
            static constexpr int MAX_POWER_TWO = countTrailingZeros(Mod - 1);
            static constexpr size_t TABLE_SIZE = 32;

            static constexpr std::array<MontgomeryModular<Mod>, TABLE_SIZE> buildSumE(bool invert) {
                std::array<MontgomeryModular<Mod>, TABLE_SIZE> es{};
                std::array<MontgomeryModular<Mod>, TABLE_SIZE> ies{};
                constexpr uint32_t primitiveRoot = getPrimitiveRoot(Mod);

                es[MAX_POWER_TWO] =
                    MontgomeryModular<Mod>(primitiveRoot).power((Mod - 1) >> MAX_POWER_TWO);
                ies[MAX_POWER_TWO] = es[MAX_POWER_TWO].inverse();

                for (int index = MAX_POWER_TWO; index >= 1; --index) {
                    es[index - 1] = es[index] * es[index];
                    ies[index - 1] = ies[index] * ies[index];
                }

                std::array<MontgomeryModular<Mod>, TABLE_SIZE> table{};
                MontgomeryModular<Mod> prod(1);
                MontgomeryModular<Mod> iprod(1);
                for (int index = 0; index <= MAX_POWER_TWO - 2; ++index) {
                    table[index] = invert ? (ies[index + 2] * iprod) : (es[index + 2] * prod);
                    prod *= ies[index + 2];
                    iprod *= es[index + 2];
                }
                return table;
            }

          public:
            static constexpr std::array<MontgomeryModular<Mod>, TABLE_SIZE> sumE = buildSumE(false);
            static constexpr std::array<MontgomeryModular<Mod>, TABLE_SIZE> sumIE = buildSumE(true);
        };

        template <uint32_t Mod>
        inline void fastNumberTheoreticTransform(core::FastVector<MontgomeryModular<Mod>>& sequence,
                                                 bool invert) {
            static_assert(Mod > 2 && (Mod & 1) == 1 && Mod < 0x80000000U,
                          "NTT requires an odd modulus in (2, 2^31)");

            size_t sizeValue = sequence.size();
            MAISTRIE_ASSERT((sizeValue & (sizeValue - 1)) == 0 && "Size must be a power of 2.");
            if (sizeValue <= 1) {
                return;
            }
            MAISTRIE_ASSERT(((Mod - 1) & (sizeValue - 1)) == 0 &&
                            "Modulus - 1 must be divisible by transform size.");

            int logSize = countTrailingZeros(sizeValue);
            MontgomeryModular<Mod>* data = sequence.data();
            const auto& sumE = NTTRoots<Mod>::sumE;
            const auto& sumIE = NTTRoots<Mod>::sumIE;
            const MontgomeryModular<Mod> one(1);

            if (!invert) {
                for (int phase = 0; phase < logSize; ++phase) {
                    size_t width = static_cast<size_t>(1) << phase;
                    size_t halfLength = static_cast<size_t>(1) << (logSize - 1 - phase);
                    MontgomeryModular<Mod> root = one;
                    for (size_t block = 0; block < width; ++block) {
                        size_t offset = block << (logSize - phase);
                        for (size_t index = 0; index < halfLength; ++index) {
                            MontgomeryModular<Mod> leftValue = data[offset + index];
                            MontgomeryModular<Mod> rightValue =
                                data[offset + index + halfLength] * root;
                            data[offset + index] = leftValue + rightValue;
                            data[offset + index + halfLength] = leftValue - rightValue;
                        }
                        if (block + 1 < width) {
                            root *= sumE[countTrailingZeros(static_cast<uint64_t>(~block))];
                        }
                    }
                }
            } else {
                for (int phase = logSize - 1; phase >= 0; --phase) {
                    size_t width = static_cast<size_t>(1) << phase;
                    size_t halfLength = static_cast<size_t>(1) << (logSize - 1 - phase);
                    MontgomeryModular<Mod> invRoot = one;
                    for (size_t block = 0; block < width; ++block) {
                        size_t offset = block << (logSize - phase);
                        for (size_t index = 0; index < halfLength; ++index) {
                            MontgomeryModular<Mod> leftValue = data[offset + index];
                            MontgomeryModular<Mod> rightValue = data[offset + index + halfLength];
                            data[offset + index] = leftValue + rightValue;
                            data[offset + index + halfLength] = (leftValue - rightValue) * invRoot;
                        }
                        if (block + 1 < width) {
                            invRoot *= sumIE[countTrailingZeros(static_cast<uint64_t>(~block))];
                        }
                    }
                }

                MontgomeryModular<Mod> inverseSize = MontgomeryModular<Mod>(sizeValue).inverse();
                for (size_t index = 0; index < sizeValue; ++index) {
                    data[index] *= inverseSize;
                }
            }
        }

        template <uint32_t Mod>
        inline void fastNumberTheoreticTransform(core::FastVector<Modular<Mod>>& sequence,
                                                 bool invert) {
            static_assert(Mod > 2 && (Mod & 1) == 1 && Mod < 0x80000000U,
                          "NTT requires an odd modulus in (2, 2^31)");

            size_t sizeValue = sequence.size();
            MAISTRIE_ASSERT((sizeValue & (sizeValue - 1)) == 0 && "Size must be a power of 2.");
            if (sizeValue <= 1) {
                return;
            }

            core::FastVector<MontgomeryModular<Mod>> transformed(sizeValue);
            for (size_t index = 0; index < sizeValue; ++index) {
                transformed[index] = MontgomeryModular<Mod>(sequence[index].val());
            }

            fastNumberTheoreticTransform(transformed, invert);

            for (size_t index = 0; index < sizeValue; ++index) {
                sequence[index] = Modular<Mod>(transformed[index].val());
            }
        }

        template <uint32_t Mod>
        core::FastVector<MontgomeryModular<Mod>>
        multiply(const core::FastVector<MontgomeryModular<Mod>>& first,
                 const core::FastVector<MontgomeryModular<Mod>>& second) {
            if (first.empty() || second.empty()) {
                return {};
            }

            size_t resultSize = first.size() + second.size() - 1;
            size_t sizeValue = 1;
            while (sizeValue < resultSize) {
                sizeValue <<= 1;
            }

            core::FastVector<MontgomeryModular<Mod>> leftPoly = first;
            leftPoly.resize(sizeValue);
            core::FastVector<MontgomeryModular<Mod>> rightPoly = second;
            rightPoly.resize(sizeValue);

            fastNumberTheoreticTransform(leftPoly, false);
            fastNumberTheoreticTransform(rightPoly, false);

            for (size_t index = 0; index < sizeValue; ++index) {
                leftPoly[index] *= rightPoly[index];
            }

            fastNumberTheoreticTransform(leftPoly, true);
            leftPoly.resize(resultSize);
            return leftPoly;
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

            core::FastVector<MontgomeryModular<Mod>> leftPoly(sizeValue);
            for (size_t index = 0; index < first.size(); ++index) {
                leftPoly[index] = MontgomeryModular<Mod>(first[index].val());
            }

            core::FastVector<MontgomeryModular<Mod>> rightPoly(sizeValue);
            for (size_t index = 0; index < second.size(); ++index) {
                rightPoly[index] = MontgomeryModular<Mod>(second[index].val());
            }

            fastNumberTheoreticTransform(leftPoly, false);
            fastNumberTheoreticTransform(rightPoly, false);

            for (size_t index = 0; index < sizeValue; ++index) {
                leftPoly[index] *= rightPoly[index];
            }

            fastNumberTheoreticTransform(leftPoly, true);

            core::FastVector<Modular<Mod>> result(resultSize);
            for (size_t index = 0; index < resultSize; ++index) {
                result[index] = Modular<Mod>(leftPoly[index].val());
            }
            return result;
        }

    } // namespace mathematics
} // namespace maistrie

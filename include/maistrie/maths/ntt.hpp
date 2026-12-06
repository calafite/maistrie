#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "bits.hpp"
#include "mint.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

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

    template <uint32_t Mod>
    class NTTRoots {
    public:
        static_assert(
            Mod > 2 && (Mod & 1) == 1 && Mod < 0x80000000U,
            "NTTRoots requires an odd modulus in (2, 2^31)"
        );

    private:
        static constexpr int MAX_POWER_TWO = countTrailingZeros(Mod - 1);
        static constexpr size_t TABLE_SIZE = 32;

        static constexpr std::array<MontgomeryModular<Mod>, TABLE_SIZE>
        buildSumE(bool invert, int shift) {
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
            for (int index = 0; index <= MAX_POWER_TWO - 2 - shift; ++index) {
                table[index] =
                    invert ? (ies[index + 2 + shift] * iprod) : (es[index + 2 + shift] * prod);
                prod *= ies[index + 2 + shift];
                iprod *= es[index + 2 + shift];
            }
            return table;
        }

        static constexpr MontgomeryModular<Mod> buildImaginaryUnit(bool invert) {
            constexpr uint32_t primitiveRoot = getPrimitiveRoot(Mod);
            MontgomeryModular<Mod> unit =
                MontgomeryModular<Mod>(primitiveRoot).power((Mod - 1) >> 2);
            return invert ? unit.inverse() : unit;
        }

    public:
        static constexpr std::array<MontgomeryModular<Mod>, TABLE_SIZE> sumE = buildSumE(false, 0);
        static constexpr std::array<MontgomeryModular<Mod>, TABLE_SIZE> sumIE = buildSumE(true, 0);
        static constexpr std::array<MontgomeryModular<Mod>, TABLE_SIZE> rate3 = buildSumE(false, 1);
        static constexpr std::array<MontgomeryModular<Mod>, TABLE_SIZE> irate3 = buildSumE(true, 1);
        static constexpr MontgomeryModular<Mod> imaginaryUnit = buildImaginaryUnit(false);
        static constexpr MontgomeryModular<Mod> inverseImaginaryUnit = buildImaginaryUnit(true);
    };

    template <uint32_t Mod>
    inline void
    numberTheoreticTransformRaw(uint32_t* data, size_t sizeValue, bool invert, bool scale) {
        using Mint = MontgomeryModular<Mod>;
        constexpr uint32_t TWO_MOD = Mod << 1;
        constexpr uint64_t BIAS = uint64_t(Mod) << 2;
        constexpr uint64_t DOUBLE_BIAS = BIAS << 1;
        const uint32_t oneRaw = Mint::rawOne();
        const auto& sumE = NTTRoots<Mod>::sumE;
        const auto& rate3 = NTTRoots<Mod>::rate3;
        const auto& irate3 = NTTRoots<Mod>::irate3;

        for (size_t index = 0; index < sizeValue; ++index) {
            data[index] -= TWO_MOD & static_cast<uint32_t>(-(data[index] >= TWO_MOD));
        }

        int logSize = countTrailingZeros(sizeValue);
        if (!invert) {
            int len = 0;
            while (len < logSize) {
                if (logSize - len == 1) {
                    size_t p = static_cast<size_t>(1) << (logSize - len - 1);
                    uint32_t rot = oneRaw;
                    for (size_t block = 0; block < (static_cast<size_t>(1) << len); ++block) {
                        size_t offset = block << (logSize - len);
                        for (size_t index = 0; index < p; ++index) {
                            uint32_t leftValue = data[offset + index];
                            uint32_t rightValue = Mint::reduceProduct(
                                static_cast<uint64_t>(data[offset + index + p]) * rot
                            );
                            uint32_t sum = leftValue + rightValue;
                            sum -= TWO_MOD & static_cast<uint32_t>(-(sum >= TWO_MOD));
                            uint32_t diff = leftValue + TWO_MOD - rightValue;
                            diff -= TWO_MOD & static_cast<uint32_t>(-(diff >= TWO_MOD));
                            data[offset + index] = sum;
                            data[offset + index + p] = diff;
                        }
                        if (block + 1 < (static_cast<size_t>(1) << len)) {
                            rot = Mint::reduceProduct(
                                static_cast<uint64_t>(rot)
                                * sumE[countTrailingZeros(static_cast<uint64_t>(~block))].rawValue()
                            );
                        }
                    }
                    ++len;
                } else {
                    size_t p = static_cast<size_t>(1) << (logSize - len - 2);
                    uint32_t rot = oneRaw;
                    uint32_t imag = NTTRoots<Mod>::imaginaryUnit.rawValue();
                    imag -= Mod & static_cast<uint32_t>(-(imag >= Mod));
                    for (size_t block = 0; block < (static_cast<size_t>(1) << len); ++block) {
                        uint32_t rot2 = Mint::reduceProduct(static_cast<uint64_t>(rot) * rot);
                        uint32_t rot3 = Mint::reduceProduct(static_cast<uint64_t>(rot2) * rot);
                        size_t offset = block << (logSize - len);
                        for (size_t index = 0; index < p; ++index) {
                            uint64_t a0 = data[offset + index];
                            uint64_t a1 = Mint::reduceProduct(
                                static_cast<uint64_t>(data[offset + index + p]) * rot
                            );
                            uint64_t a2 = Mint::reduceProduct(
                                static_cast<uint64_t>(data[offset + index + 2 * p]) * rot2
                            );
                            uint64_t a3 = Mint::reduceProduct(
                                static_cast<uint64_t>(data[offset + index + 3 * p]) * rot3
                            );
                            uint32_t imagInput =
                                static_cast<uint32_t>(a1) + TWO_MOD - static_cast<uint32_t>(a3);
                            imagInput -= TWO_MOD & static_cast<uint32_t>(-(imagInput >= TWO_MOD));
                            uint64_t imagTerm =
                                Mint::reduceProduct(static_cast<uint64_t>(imagInput) * imag);
                            uint64_t na2 = BIAS - a2;
                            data[offset + index] = static_cast<uint32_t>((a0 + a2 + a1 + a3) % Mod);
                            data[offset + index + p] =
                                static_cast<uint32_t>((a0 + a2 + DOUBLE_BIAS - a1 - a3) % Mod);
                            data[offset + index + 2 * p] =
                                static_cast<uint32_t>((a0 + na2 + imagTerm) % Mod);
                            data[offset + index + 3 * p] =
                                static_cast<uint32_t>((a0 + na2 + BIAS - imagTerm) % Mod);
                        }
                        if (block + 1 < (static_cast<size_t>(1) << len)) {
                            rot = Mint::reduceProduct(
                                static_cast<uint64_t>(rot)
                                * rate3[countTrailingZeros(static_cast<uint64_t>(~block))]
                                      .rawValue()
                            );
                        }
                    }
                    len += 2;
                }
            }
        } else {
            int len = logSize;
            while (len > 0) {
                if (len == 1) {
                    size_t p = static_cast<size_t>(1) << (logSize - 1);
                    for (size_t index = 0; index < p; ++index) {
                        uint32_t leftValue = data[index];
                        uint32_t rightValue = data[index + p];
                        uint32_t sum = leftValue + rightValue;
                        sum -= TWO_MOD & static_cast<uint32_t>(-(sum >= TWO_MOD));
                        uint32_t diff = leftValue + TWO_MOD - rightValue;
                        diff -= TWO_MOD & static_cast<uint32_t>(-(diff >= TWO_MOD));
                        data[index] = sum;
                        data[index + p] = diff;
                    }
                    --len;
                } else {
                    size_t p = static_cast<size_t>(1) << (logSize - len);
                    uint32_t irot = oneRaw;
                    uint32_t iimag = NTTRoots<Mod>::inverseImaginaryUnit.rawValue();
                    iimag -= Mod & static_cast<uint32_t>(-(iimag >= Mod));
                    for (size_t block = 0; block < (static_cast<size_t>(1) << (len - 2)); ++block) {
                        uint32_t irot2 = Mint::reduceProduct(static_cast<uint64_t>(irot) * irot);
                        uint32_t irot3 = Mint::reduceProduct(static_cast<uint64_t>(irot2) * irot);
                        size_t offset = block << (logSize - len + 2);
                        for (size_t index = 0; index < p; ++index) {
                            uint64_t a0 = data[offset + index];
                            uint64_t a1 = data[offset + index + p];
                            uint64_t a2 = data[offset + index + 2 * p];
                            uint64_t a3 = data[offset + index + 3 * p];
                            uint32_t imagInput =
                                static_cast<uint32_t>(a2) + TWO_MOD - static_cast<uint32_t>(a3);
                            imagInput -= TWO_MOD & static_cast<uint32_t>(-(imagInput >= TWO_MOD));
                            uint64_t imagTerm =
                                Mint::reduceProduct(static_cast<uint64_t>(imagInput) * iimag);
                            data[offset + index] = static_cast<uint32_t>((a0 + a1 + a2 + a3) % Mod);
                            data[offset + index + p] =
                                Mint::reduceProduct(((a0 + BIAS - a1 + imagTerm) % Mod) * irot);
                            data[offset + index + 2 * p] = Mint::reduceProduct(
                                ((a0 + a1 + DOUBLE_BIAS - a2 - a3) % Mod) * irot2
                            );
                            data[offset + index + 3 * p] = Mint::reduceProduct(
                                ((a0 + DOUBLE_BIAS - a1 - imagTerm) % Mod) * irot3
                            );
                        }
                        if (block + 1 < (static_cast<size_t>(1) << (len - 2))) {
                            irot = Mint::reduceProduct(
                                static_cast<uint64_t>(irot)
                                * irate3[countTrailingZeros(static_cast<uint64_t>(~block))]
                                      .rawValue()
                            );
                        }
                    }
                    len -= 2;
                }
            }

            if (scale) {
                uint32_t inverseSize = Mint(sizeValue).inverse().rawValue();
                for (size_t index = 0; index < sizeValue; ++index) {
                    data[index] =
                        Mint::reduceProduct(static_cast<uint64_t>(data[index]) * inverseSize);
                }
            }
        }
    }

    template <uint32_t Mod>
    inline void
    numberTheoreticTransformWide(core::FastVector<MontgomeryModular<Mod>>& sequence, bool invert) {
        size_t sizeValue = sequence.size();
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
    inline void
    fastNumberTheoreticTransform(core::FastVector<MontgomeryModular<Mod>>& sequence, bool invert) {
        static_assert(
            Mod > 2 && (Mod & 1) == 1 && Mod < 0x80000000U,
            "NTT requires an odd modulus in (2, 2^31)"
        );

        size_t sizeValue = sequence.size();
        MAISTRIE_ASSERT((sizeValue & (sizeValue - 1)) == 0 && "Size must be a power of 2.");
        if (sizeValue <= 1) {
            return;
        }
        MAISTRIE_ASSERT(
            ((Mod - 1) & (sizeValue - 1)) == 0 && "Modulus - 1 must be divisible by transform size."
        );

        if constexpr (Mod <= (1U << 30)) {
            numberTheoreticTransformRaw<Mod>(
                reinterpret_cast<uint32_t*>(sequence.data()),
                sizeValue,
                invert,
                true
            );
        } else {
            numberTheoreticTransformWide(sequence, invert);
        }
    }

    template <uint32_t Mod>
    inline void
    fastNumberTheoreticTransform(core::FastVector<Modular<Mod>>& sequence, bool invert) {
        static_assert(
            Mod > 2 && (Mod & 1) == 1 && Mod < 0x80000000U,
            "NTT requires an odd modulus in (2, 2^31)"
        );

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
    inline core::FastVector<MontgomeryModular<Mod>> multiplyNaive(
        const core::FastVector<MontgomeryModular<Mod>>& first,
        const core::FastVector<MontgomeryModular<Mod>>& second,
        size_t resultSize
    ) {
        using Mint = MontgomeryModular<Mod>;
        constexpr uint32_t TWO_MOD = Mod << 1;
        core::FastVector<uint64_t> sums(resultSize);
        std::memset(sums.data(), 0, resultSize * sizeof(uint64_t));
        const core::FastVector<MontgomeryModular<Mod>>& shorter =
            first.size() < second.size() ? first : second;
        const core::FastVector<MontgomeryModular<Mod>>& longer =
            first.size() < second.size() ? second : first;
        for (size_t i = 0; i < longer.size(); ++i) {
            uint32_t outerRaw = longer[i].rawValue();
            outerRaw -= TWO_MOD & static_cast<uint32_t>(-(outerRaw >= TWO_MOD));
            uint64_t* row = sums.data() + i;
            const MontgomeryModular<Mod>* inner = shorter.data();
            for (size_t j = 0; j < shorter.size(); ++j) {
                uint32_t innerRaw = inner[j].rawValue();
                innerRaw -= TWO_MOD & static_cast<uint32_t>(-(innerRaw >= TWO_MOD));
                row[j] += Mint::reduceProduct(static_cast<uint64_t>(outerRaw) * innerRaw);
            }
        }
        core::FastVector<Mint> result(resultSize);
        for (size_t index = 0; index < resultSize; ++index) {
            result[index] = Mint::raw(static_cast<uint32_t>(sums[index] % Mod));
        }
        return result;
    }

    template <uint32_t Mod>
    inline core::FastVector<MontgomeryModular<Mod>> multiplyNaiveWide(
        const core::FastVector<MontgomeryModular<Mod>>& first,
        const core::FastVector<MontgomeryModular<Mod>>& second,
        size_t resultSize
    ) {
        core::FastVector<MontgomeryModular<Mod>> result(resultSize);
        for (size_t i = 0; i < first.size(); ++i) {
            for (size_t j = 0; j < second.size(); ++j) {
                result[i + j] += first[i] * second[j];
            }
        }
        return result;
    }

    template <uint32_t Mod>
    core::FastVector<MontgomeryModular<Mod>> multiply(
        const core::FastVector<MontgomeryModular<Mod>>& first,
        const core::FastVector<MontgomeryModular<Mod>>& second
    ) {
        if (first.empty() || second.empty()) {
            return {};
        }

        size_t resultSize = first.size() + second.size() - 1;
        size_t sizeValue = 1;
        while (sizeValue < resultSize) {
            sizeValue <<= 1;
        }
        if (static_cast<double>(first.size()) * static_cast<double>(second.size()) <= 2.0
                * static_cast<double>(sizeValue)
                * static_cast<double>(countTrailingZeros(sizeValue))) {
            if constexpr (Mod <= (1U << 30)) {
                return multiplyNaive(first, second, resultSize);
            } else {
                return multiplyNaiveWide(first, second, resultSize);
            }
        }

        core::FastVector<MontgomeryModular<Mod>> leftPoly(sizeValue);
        std::memcpy(leftPoly.data(), first.data(), first.size() * sizeof(MontgomeryModular<Mod>));
        core::FastVector<MontgomeryModular<Mod>> rightPoly;
        if (&first != &second) {
            rightPoly = core::FastVector<MontgomeryModular<Mod>>(sizeValue);
            std::memcpy(
                rightPoly.data(),
                second.data(),
                second.size() * sizeof(MontgomeryModular<Mod>)
            );
        }

        if constexpr (Mod <= (1U << 30)) {
            using Mint = MontgomeryModular<Mod>;
            numberTheoreticTransformRaw<Mod>(
                reinterpret_cast<uint32_t*>(leftPoly.data()),
                sizeValue,
                false,
                false
            );
            uint32_t inverseSize = Mint(sizeValue).inverse().rawValue();
            uint32_t* leftData = reinterpret_cast<uint32_t*>(leftPoly.data());
            if (&first == &second) {
                for (size_t index = 0; index < sizeValue; ++index) {
                    uint64_t product = Mint::reduceProduct(
                        static_cast<uint64_t>(leftData[index]) * leftData[index]
                    );
                    leftData[index] = Mint::reduceProduct(product * inverseSize);
                }
            } else {
                numberTheoreticTransformRaw<Mod>(
                    reinterpret_cast<uint32_t*>(rightPoly.data()),
                    sizeValue,
                    false,
                    false
                );
                const uint32_t* rightData = reinterpret_cast<const uint32_t*>(rightPoly.data());
                for (size_t index = 0; index < sizeValue; ++index) {
                    uint64_t product = Mint::reduceProduct(
                        static_cast<uint64_t>(leftData[index]) * rightData[index]
                    );
                    leftData[index] = Mint::reduceProduct(product * inverseSize);
                }
            }
            numberTheoreticTransformRaw<Mod>(leftData, sizeValue, true, false);
        } else {
            fastNumberTheoreticTransform(leftPoly, false);
            if (&first == &second) {
                for (size_t index = 0; index < sizeValue; ++index) {
                    leftPoly[index] *= leftPoly[index];
                }
            } else {
                fastNumberTheoreticTransform(rightPoly, false);
                for (size_t index = 0; index < sizeValue; ++index) {
                    leftPoly[index] *= rightPoly[index];
                }
            }
            fastNumberTheoreticTransform(leftPoly, true);
        }

        leftPoly.resize(resultSize);
        return leftPoly;
    }

    template <uint32_t Mod>
    core::FastVector<Modular<Mod>> multiply(
        const core::FastVector<Modular<Mod>>& first,
        const core::FastVector<Modular<Mod>>& second
    ) {
        if (first.empty() || second.empty()) {
            return {};
        }

        size_t resultSize = first.size() + second.size() - 1;
        size_t sizeValue = 1;
        while (sizeValue < resultSize) {
            sizeValue <<= 1;
        }
        if (static_cast<double>(first.size()) * static_cast<double>(second.size()) <= 2.0
                * static_cast<double>(sizeValue)
                * static_cast<double>(countTrailingZeros(sizeValue))) {
            core::FastVector<Modular<Mod>> result(resultSize);
            for (size_t i = 0; i < first.size(); ++i) {
                for (size_t j = 0; j < second.size(); ++j) {
                    result[i + j] += first[i] * second[j];
                }
            }
            return result;
        }

        core::FastVector<MontgomeryModular<Mod>> leftPoly(sizeValue);
        for (size_t index = 0; index < first.size(); ++index) {
            leftPoly[index] = MontgomeryModular<Mod>(first[index].val());
        }

        if constexpr (Mod <= (1U << 30)) {
            using Mint = MontgomeryModular<Mod>;
            numberTheoreticTransformRaw<Mod>(
                reinterpret_cast<uint32_t*>(leftPoly.data()),
                sizeValue,
                false,
                false
            );
            uint32_t inverseSize = Mint(sizeValue).inverse().rawValue();
            uint32_t* leftData = reinterpret_cast<uint32_t*>(leftPoly.data());
            if (&first == &second) {
                for (size_t index = 0; index < sizeValue; ++index) {
                    uint64_t product = Mint::reduceProduct(
                        static_cast<uint64_t>(leftData[index]) * leftData[index]
                    );
                    leftData[index] = Mint::reduceProduct(product * inverseSize);
                }
            } else {
                core::FastVector<MontgomeryModular<Mod>> rightPoly(sizeValue);
                for (size_t index = 0; index < second.size(); ++index) {
                    rightPoly[index] = MontgomeryModular<Mod>(second[index].val());
                }
                numberTheoreticTransformRaw<Mod>(
                    reinterpret_cast<uint32_t*>(rightPoly.data()),
                    sizeValue,
                    false,
                    false
                );
                const uint32_t* rightData = reinterpret_cast<const uint32_t*>(rightPoly.data());
                for (size_t index = 0; index < sizeValue; ++index) {
                    uint64_t product = Mint::reduceProduct(
                        static_cast<uint64_t>(leftData[index]) * rightData[index]
                    );
                    leftData[index] = Mint::reduceProduct(product * inverseSize);
                }
            }
            numberTheoreticTransformRaw<Mod>(leftData, sizeValue, true, false);
        } else {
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
        }

        core::FastVector<Modular<Mod>> result(resultSize);
        for (size_t index = 0; index < resultSize; ++index) {
            result[index] = Modular<Mod>(leftPoly[index].val());
        }
        return result;
    }

} // namespace mathematics
} // namespace maistrie

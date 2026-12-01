#pragma once

#include "../core/assert.hpp"
#include "../io/io.hpp"
#include <cstdint>
#include <type_traits>
#include <utility>

namespace maistrie {
    namespace mathematics {

        template <uint32_t Mod> class Modular {
          public:
            static_assert(Mod > 0, "Modulus must be strictly positive");

          private:
            uint32_t value;

          public:
            constexpr Modular() : value(0) {}

            template <typename Type, typename = std::enable_if_t<std::is_integral_v<Type>>>
            constexpr Modular(Type initialValue) {
                using UnsignedType = std::make_unsigned_t<Type>;

                if constexpr (std::is_signed_v<Type>) {
                    if (initialValue >= 0) {
                        value =
                            static_cast<uint32_t>(static_cast<UnsignedType>(initialValue) % Mod);
                    } else {
                        long long rem = static_cast<long long>(initialValue) % Mod;
                        value = static_cast<uint32_t>(rem == 0 ? 0 : rem + Mod);
                    }
                } else {
                    value = static_cast<uint32_t>(initialValue % Mod);
                }
            }

            constexpr uint32_t val() const noexcept {
                return value;
            }

            constexpr Modular operator+() const {
                return *this;
            }
            constexpr Modular operator-() const {
                return Modular() - *this;
            }

            constexpr Modular& operator+=(const Modular& other) {
                uint32_t res = value + other.value;
                value = res - (Mod & static_cast<uint32_t>(-(res >= Mod)));
                return *this;
            }

            constexpr Modular& operator-=(const Modular& other) {
                uint32_t res = value - other.value;
                value = res + (Mod & static_cast<uint32_t>(-(value < other.value)));
                return *this;
            }

            constexpr Modular& operator*=(const Modular& other) {
                value = static_cast<uint32_t>((static_cast<uint64_t>(value) * other.value) % Mod);
                return *this;
            }

            constexpr Modular& operator/=(const Modular& other) {
                return *this *= other.inverse();
            }

            constexpr Modular& operator++() {
                uint32_t res = value + 1;
                value = res - (Mod & static_cast<uint32_t>(-(res == Mod)));
                return *this;
            }

            constexpr Modular operator++(int) {
                Modular copy = *this;
                ++(*this);
                return copy;
            }

            constexpr Modular& operator--() {
                uint32_t res = value - 1;
                value = res + (Mod & static_cast<uint32_t>(-(value == 0)));
                return *this;
            }

            constexpr Modular operator--(int) {
                Modular copy = *this;
                --(*this);
                return copy;
            }

            constexpr Modular inverse() const {
                if constexpr (Mod <= 0x7FFFFFFF) {
                    int32_t a = value, b = Mod, u = 1, v = 0;
                    while (b != 0) {
                        int32_t t = a / b;
                        a -= t * b;
                        std::swap(a, b);
                        u -= t * v;
                        std::swap(u, v);
                    }
                    MAISTRIE_ASSERT(a == 1 && "Modular inverse does not exist (not coprime).");
                    return Modular(u);
                } else {
                    int64_t a = value, b = Mod, u = 1, v = 0;
                    while (b != 0) {
                        int64_t t = a / b;
                        a -= t * b;
                        std::swap(a, b);
                        u -= t * v;
                        std::swap(u, v);
                    }
                    MAISTRIE_ASSERT(a == 1 && "Modular inverse does not exist (not coprime).");
                    return Modular(u);
                }
            }

            constexpr Modular power(long long exponent) const {
                Modular result(1);
                Modular base(*this);
                if (exponent < 0) {
                    base = base.inverse();
                    exponent = -exponent;
                }
                uint64_t exp = exponent;
                while (exp > 0) {
                    if (exp & 1)
                        result *= base;
                    base *= base;
                    exp >>= 1;
                }
                return result;
            }

            friend constexpr Modular operator+(Modular left, const Modular& right) {
                return left += right;
            }
            friend constexpr Modular operator-(Modular left, const Modular& right) {
                return left -= right;
            }
            friend constexpr Modular operator*(Modular left, const Modular& right) {
                return left *= right;
            }
            friend constexpr Modular operator/(Modular left, const Modular& right) {
                return left /= right;
            }
            friend constexpr bool operator==(const Modular& left, const Modular& right) {
                return left.value == right.value;
            }
            friend constexpr bool operator!=(const Modular& left, const Modular& right) {
                return left.value != right.value;
            }

            template <uint32_t M>
            friend inline io::Printer& operator<<(io::Printer& printer, const Modular<M>& number);

            template <uint32_t M>
            friend inline io::Scanner& operator>>(io::Scanner& scanner, Modular<M>& number);
        };

        template <uint32_t Mod>
        inline io::Printer& operator<<(io::Printer& printer, const Modular<Mod>& number) {
            return printer << number.value;
        }

        template <uint32_t Mod>
        inline io::Scanner& operator>>(io::Scanner& scanner, Modular<Mod>& number) {
            long long temporary;
            scanner >> temporary;
            number = Modular<Mod>(temporary);
            return scanner;
        }

        template <uint32_t Mod> class MontgomeryModular {
          public:
            static_assert(Mod > 1 && (Mod & 1) == 1 && Mod < 0x80000000U,
                          "MontgomeryModular requires an odd modulus in (1, 2^31)");

          private:
            static constexpr uint32_t computeModInverse() noexcept {
                uint32_t inverseValue = 1;
                for (int step = 0; step < 5; ++step) {
                    inverseValue *= 2U - Mod * inverseValue;
                }
                return inverseValue;
            }

            static constexpr uint32_t MOD_INV = computeModInverse();
            static constexpr uint32_t R2 =
                static_cast<uint32_t>((-static_cast<uint64_t>(Mod)) % Mod);
            static constexpr uint32_t ONE = static_cast<uint32_t>((1ULL << 32) % Mod);
            static constexpr bool NEEDS_STRICT_RANGE = (Mod > (1U << 30));

            uint32_t value;

            static constexpr uint32_t reduce(uint64_t product) noexcept {
                uint32_t reduced =
                    static_cast<uint32_t>(product >> 32) + Mod -
                    static_cast<uint32_t>(
                        (static_cast<uint64_t>(static_cast<uint32_t>(product) * MOD_INV) * Mod) >>
                        32);
                if constexpr (NEEDS_STRICT_RANGE) {
                    reduced -= Mod & static_cast<uint32_t>(-(reduced >= Mod));
                }
                return reduced;
            }

          public:
            constexpr MontgomeryModular() noexcept : value(0) {}

            static constexpr MontgomeryModular raw(uint32_t rawValue) noexcept {
                MontgomeryModular result;
                if constexpr (NEEDS_STRICT_RANGE) {
                    rawValue -= Mod & static_cast<uint32_t>(-(rawValue >= Mod));
                }
                result.value = rawValue;
                return result;
            }

            template <typename Type, typename = std::enable_if_t<std::is_integral_v<Type>>>
            constexpr MontgomeryModular(Type initialValue) noexcept : value(0) {
                using UnsignedType = std::make_unsigned_t<Type>;
                uint32_t normalized = 0;

                if constexpr (std::is_signed_v<Type>) {
                    if (initialValue >= 0) {
                        normalized =
                            static_cast<uint32_t>(static_cast<UnsignedType>(initialValue) % Mod);
                    } else {
                        UnsignedType absValue =
                            static_cast<UnsignedType>(0) - static_cast<UnsignedType>(initialValue);
                        uint32_t remainder = static_cast<uint32_t>(absValue % Mod);
                        normalized = remainder == 0 ? 0 : Mod - remainder;
                    }
                } else {
                    normalized = static_cast<uint32_t>(initialValue % Mod);
                }

                value = reduce(static_cast<uint64_t>(normalized) * R2);
            }

            constexpr uint32_t val() const noexcept {
                uint32_t reduced = reduce(value);
                return reduced >= Mod ? reduced - Mod : reduced;
            }

            constexpr MontgomeryModular operator+() const noexcept {
                return *this;
            }

            constexpr MontgomeryModular operator-() const noexcept {
                return MontgomeryModular() - *this;
            }

            constexpr MontgomeryModular& operator+=(const MontgomeryModular& other) noexcept {
                if constexpr (NEEDS_STRICT_RANGE) {
                    uint32_t sum = value + other.value;
                    value = sum - (Mod & static_cast<uint32_t>(-(sum >= Mod)));
                } else {
                    constexpr uint32_t doubleMod = Mod << 1;
                    uint32_t sum = value + other.value;
                    value = sum - (doubleMod & static_cast<uint32_t>(-(sum >= doubleMod)));
                }
                return *this;
            }

            constexpr MontgomeryModular& operator-=(const MontgomeryModular& other) noexcept {
                if constexpr (NEEDS_STRICT_RANGE) {
                    uint32_t diff = value - other.value;
                    value = diff + (Mod & static_cast<uint32_t>(-(value < other.value)));
                } else {
                    constexpr uint32_t doubleMod = Mod << 1;
                    uint32_t diff = value - other.value;
                    value = diff + (doubleMod & static_cast<uint32_t>(-(value < other.value)));
                }
                return *this;
            }

            constexpr MontgomeryModular& operator*=(const MontgomeryModular& other) noexcept {
                value = reduce(static_cast<uint64_t>(value) * other.value);
                return *this;
            }

            constexpr MontgomeryModular& operator/=(const MontgomeryModular& other) {
                return *this *= other.inverse();
            }

            constexpr MontgomeryModular& operator++() noexcept {
                return *this += raw(ONE);
            }

            constexpr MontgomeryModular operator++(int) noexcept {
                MontgomeryModular copy = *this;
                ++(*this);
                return copy;
            }

            constexpr MontgomeryModular& operator--() noexcept {
                return *this -= raw(ONE);
            }

            constexpr MontgomeryModular operator--(int) noexcept {
                MontgomeryModular copy = *this;
                --(*this);
                return copy;
            }

            constexpr MontgomeryModular inverse() const {
                int32_t first = static_cast<int32_t>(val());
                int32_t second = static_cast<int32_t>(Mod);
                int32_t coeffFirst = 1;
                int32_t coeffSecond = 0;

                while (second != 0) {
                    int32_t quotient = first / second;
                    int32_t nextVal = first - quotient * second;
                    first = second;
                    second = nextVal;
                    int32_t nextCoeff = coeffFirst - quotient * coeffSecond;
                    coeffFirst = coeffSecond;
                    coeffSecond = nextCoeff;
                }

                MAISTRIE_ASSERT(first == 1 && "Modular inverse does not exist (not coprime).");
                return MontgomeryModular(coeffFirst);
            }

            constexpr MontgomeryModular power(long long exponent) const {
                MontgomeryModular result = raw(ONE);
                MontgomeryModular base(*this);
                uint64_t exp = static_cast<uint64_t>(exponent);
                if (exponent < 0) {
                    base = base.inverse();
                    exp = 0ULL - exp;
                }
                while (exp > 0) {
                    if (exp & 1) {
                        result *= base;
                    }
                    base *= base;
                    exp >>= 1;
                }
                return result;
            }

            friend constexpr MontgomeryModular operator+(MontgomeryModular left,
                                                         const MontgomeryModular& right) noexcept {
                return left += right;
            }

            friend constexpr MontgomeryModular operator-(MontgomeryModular left,
                                                         const MontgomeryModular& right) noexcept {
                return left -= right;
            }

            friend constexpr MontgomeryModular operator*(MontgomeryModular left,
                                                         const MontgomeryModular& right) noexcept {
                return left *= right;
            }

            friend constexpr MontgomeryModular operator/(MontgomeryModular left,
                                                         const MontgomeryModular& right) {
                return left /= right;
            }

            friend constexpr bool operator==(const MontgomeryModular& left,
                                             const MontgomeryModular& right) noexcept {
                uint32_t leftNormalized = left.value >= Mod ? left.value - Mod : left.value;
                uint32_t rightNormalized = right.value >= Mod ? right.value - Mod : right.value;
                return leftNormalized == rightNormalized;
            }

            friend constexpr bool operator!=(const MontgomeryModular& left,
                                             const MontgomeryModular& right) noexcept {
                return !(left == right);
            }

            template <uint32_t OtherMod>
            friend inline io::Printer& operator<<(io::Printer& printer,
                                                  const MontgomeryModular<OtherMod>& number);

            template <uint32_t OtherMod>
            friend inline io::Scanner& operator>>(io::Scanner& scanner,
                                                  MontgomeryModular<OtherMod>& number);
        };

        template <uint32_t Mod>
        inline io::Printer& operator<<(io::Printer& printer, const MontgomeryModular<Mod>& number) {
            return printer << number.val();
        }

        template <uint32_t Mod>
        inline io::Scanner& operator>>(io::Scanner& scanner, MontgomeryModular<Mod>& number) {
            long long temporary;
            scanner >> temporary;
            number = MontgomeryModular<Mod>(temporary);
            return scanner;
        }
    } // namespace mathematics
} // namespace maistrie

#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "mint.hpp"
#include <cstddef>
#include <cstdint>

namespace maistrie {
    namespace mathematics {

        template <typename MintType> class Combinatorics {
          private:
            inline static core::FastVector<MintType> factorials{};
            inline static core::FastVector<MintType> invFactorials{};

          public:
            static void ensure(size_t maxN) {
                if (factorials.size() > maxN) {
                    return;
                }
                size_t oldSize = factorials.size();
                size_t newSize = oldSize == 0 ? 1 : oldSize;
                while (newSize <= maxN) {
                    newSize <<= 1;
                }
                factorials.resize(newSize);
                invFactorials.resize(newSize);
                if (oldSize == 0) {
                    factorials[0] = MintType(1);
                    invFactorials[0] = MintType(1);
                    oldSize = 1;
                }
                for (size_t index = oldSize; index < newSize; ++index) {
                    factorials[index] = factorials[index - 1] * MintType(index);
                }
                if (newSize > oldSize) {
                    invFactorials[newSize - 1] = factorials[newSize - 1].inverse();
                    for (size_t index = newSize - 1; index > oldSize; --index) {
                        invFactorials[index - 1] = invFactorials[index] * MintType(index);
                    }
                }
            }

            [[nodiscard]] static MintType factorial(long long n) {
                if (n < 0) {
                    return MintType(0);
                }
                size_t index = static_cast<size_t>(n);
                ensure(index);
                return factorials[index];
            }

            [[nodiscard]] static MintType inverseFactorial(long long n) {
                if (n < 0) {
                    return MintType(0);
                }
                size_t index = static_cast<size_t>(n);
                ensure(index);
                return invFactorials[index];
            }

            [[nodiscard]] static MintType inverse(long long n) {
                MAISTRIE_ASSERT(n > 0);
                size_t index = static_cast<size_t>(n);
                ensure(index);
                return invFactorials[index] * factorials[index - 1];
            }

            [[nodiscard]] static MintType choose(long long n, long long k) {
                if (k < 0 || k > n) {
                    return MintType(0);
                }
                size_t nIndex = static_cast<size_t>(n);
                size_t kIndex = static_cast<size_t>(k);
                ensure(nIndex);
                return factorials[nIndex] * invFactorials[kIndex] * invFactorials[nIndex - kIndex];
            }

            [[nodiscard]] static MintType permute(long long n, long long k) {
                if (k < 0 || k > n) {
                    return MintType(0);
                }
                size_t nIndex = static_cast<size_t>(n);
                size_t kIndex = static_cast<size_t>(k);
                ensure(nIndex);
                return factorials[nIndex] * invFactorials[nIndex - kIndex];
            }

            [[nodiscard]] static MintType multichoose(long long n, long long k) {
                if (n == 0 && k == 0) {
                    return MintType(1);
                }
                if (k < 0 || n <= 0) {
                    return MintType(0);
                }
                return choose(n + k - 1, k);
            }

            [[nodiscard]] static MintType catalan(long long n) {
                if (n < 0) {
                    return MintType(0);
                }
                return factorial(2 * n) * inverseFactorial(n + 1) * inverseFactorial(n);
            }
        };

        template <uint32_t Mod> using ModCombinatorics = Combinatorics<MontgomeryModular<Mod>>;

    } // namespace mathematics
} // namespace maistrie

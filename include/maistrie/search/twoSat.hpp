#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "../ds/compressedSparseRow.hpp"
#include "stronglyConnected.hpp"
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <utility>

namespace maistrie {
    namespace search {
        class TwoSatisfiability {
          private:
            size_t variableCount;
            core::FastVector<std::pair<size_t, size_t>> edges;
            core::FastVector<uint8_t> assignment;

            [[nodiscard]] static constexpr size_t literal(size_t variable, bool value) noexcept {
                return (variable << 1) | static_cast<size_t>(!value);
            }

            [[nodiscard]] static constexpr size_t negate(size_t lit) noexcept {
                return lit ^ size_t(1);
            }

            template <typename Iterator> void atMostOneRange(Iterator first, Iterator last) {
                if (first == last) {
                    return;
                }
                size_t currentVar = first->first;
                bool currentVal = first->second;
                MAISTRIE_ASSERT(currentVar < variableCount);
                ++first;

                while (first != last) {
                    size_t nextVar = first->first;
                    bool nextVal = first->second;
                    MAISTRIE_ASSERT(nextVar < variableCount);
                    ++first;

                    either(currentVar, !currentVal, nextVar, !nextVal);
                    if (first != last) {
                        size_t prefixVar = addVariable();
                        either(currentVar, !currentVal, prefixVar, true);
                        either(nextVar, !nextVal, prefixVar, true);
                        currentVar = prefixVar;
                        currentVal = true;
                    }
                }
            }

          public:
            explicit TwoSatisfiability(size_t initialVariables = 0)
                : variableCount(initialVariables) {}

            size_t addVariable() {
                return variableCount++;
            }

            [[nodiscard]] size_t size() const noexcept {
                return variableCount;
            }

            void either(size_t firstVar, bool firstVal, size_t secondVar, bool secondVal) {
                MAISTRIE_ASSERT(firstVar < variableCount);
                MAISTRIE_ASSERT(secondVar < variableCount);
                size_t firstLit = literal(firstVar, firstVal);
                size_t secondLit = literal(secondVar, secondVal);
                edges.pushBack({negate(firstLit), secondLit});
                edges.pushBack({negate(secondLit), firstLit});
            }

            void addClause(size_t firstVar, bool firstVal, size_t secondVar, bool secondVal) {
                either(firstVar, firstVal, secondVar, secondVal);
            }

            void implies(size_t fromVar, bool fromVal, size_t toVar, bool toVal) {
                either(fromVar, !fromVal, toVar, toVal);
            }

            void setValue(size_t var, bool val) {
                either(var, val, var, val);
            }

            void addXor(size_t firstVar, bool firstVal, size_t secondVar, bool secondVal) {
                either(firstVar, firstVal, secondVar, secondVal);
                either(firstVar, !firstVal, secondVar, !secondVal);
            }

            void addEqual(size_t firstVar, bool firstVal, size_t secondVar, bool secondVal) {
                either(firstVar, !firstVal, secondVar, secondVal);
                either(firstVar, firstVal, secondVar, !secondVal);
            }

            template <typename Container> void atMostOne(const Container& literals) {
                atMostOneRange(std::begin(literals), std::end(literals));
            }

            void atMostOne(std::initializer_list<std::pair<size_t, bool>> literals) {
                atMostOneRange(literals.begin(), literals.end());
            }

            bool solve() {
                ds::CSRGraph<> implicationGraph(2 * variableCount, edges, false);
                StronglyConnectedComponents scc(implicationGraph);
                assignment.assign(variableCount, 0);

                for (size_t i = 0; i < variableCount; ++i) {
                    if (scc.componentId[2 * i] == scc.componentId[2 * i + 1]) {
                        return false;
                    }
                    assignment[i] = scc.componentId[2 * i] < scc.componentId[2 * i + 1] ? 1 : 0;
                }
                return true;
            }

            [[nodiscard]] bool value(size_t var) const noexcept {
                MAISTRIE_ASSERT(var < assignment.size());
                return assignment[var] != 0;
            }

            [[nodiscard]] const core::FastVector<uint8_t>& values() const noexcept {
                return assignment;
            }
        };

        using TwoSat = TwoSatisfiability;
    } // namespace search
} // namespace maistrie

#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include <cstddef>
#include <cstdint>
#include <utility>

namespace maistrie {
namespace string {

    template <size_t AlphabetSize = 26, int Offset = 'a'>
    class AhoCorasick {

    public:
        class Node {
        public:
            int32_t next[AlphabetSize];
            int32_t link = 0;
            int32_t exitLink = -1;
            int32_t terminalPatternCount = 0;
            int32_t matchCount = 0;

            Node() {
                for (size_t index = 0; index < AlphabetSize; ++index) {
                    next[index] = -1;
                }
            }
        };

    private:
        core::FastVector<Node> nodes;
        core::FastVector<int32_t> bfsOrder;
        core::FastVector<int32_t> patternEndNodes;
        bool isBuilt = false;
        bool isCompacted = false;

        template <typename CharType>
        static constexpr int charToEdge(CharType character) noexcept {
            if constexpr (sizeof(CharType) == 1 && Offset == 0) {
                return static_cast<int>(static_cast<unsigned char>(character));
            } else {
                return static_cast<int>(character) - Offset;
            }
        }

    public:
        AhoCorasick() {
            nodes.emplaceBack();
        }

        template <typename Container>
        size_t insert(const Container& pattern) {
            MAISTRIE_ASSERT(!isBuilt && !pattern.empty());
            int32_t state = 0;
            for (auto character : pattern) {
                int edge = charToEdge(character);
                MAISTRIE_ASSERT(edge >= 0 && edge < static_cast<int>(AlphabetSize));
                if (nodes[static_cast<size_t>(state)].next[edge] == -1) {
                    nodes[static_cast<size_t>(state)].next[edge] =
                        static_cast<int32_t>(nodes.size());
                    nodes.emplaceBack();
                }
                state = nodes[static_cast<size_t>(state)].next[edge];
            }
            ++nodes[static_cast<size_t>(state)].terminalPatternCount;
            size_t patternId = patternEndNodes.size();
            patternEndNodes.pushBack(state);
            return patternId;
        }

        void build() {
            if (isBuilt) {
                return;
            }
            bfsOrder.clear();
            bfsOrder.reserve(nodes.size());

            for (size_t edge = 0; edge < AlphabetSize; ++edge) {
                int32_t child = nodes[0].next[edge];
                if (child != -1) {
                    nodes[static_cast<size_t>(child)].link = 0;
                    bfsOrder.pushBack(child);
                } else {
                    nodes[0].next[edge] = 0;
                }
            }

            for (size_t queueIndex = 0; queueIndex < bfsOrder.size(); ++queueIndex) {
                int32_t state = bfsOrder[queueIndex];
                Node& currentNode = nodes[static_cast<size_t>(state)];
                int32_t fail = currentNode.link;
                const Node& failNode = nodes[static_cast<size_t>(fail)];

                currentNode.matchCount = currentNode.terminalPatternCount + failNode.matchCount;
                currentNode.exitLink = failNode.terminalPatternCount > 0 ? fail : failNode.exitLink;

                for (size_t edge = 0; edge < AlphabetSize; ++edge) {
                    int32_t child = currentNode.next[edge];
                    if (child != -1) {
                        nodes[static_cast<size_t>(child)].link = failNode.next[edge];
                        bfsOrder.pushBack(child);
                    } else {
                        currentNode.next[edge] = failNode.next[edge];
                    }
                }
            }

            isBuilt = true;
        }

        template <typename CharType>
        [[nodiscard]] inline int32_t step(int32_t state, CharType character) const noexcept {
            MAISTRIE_ASSERT(isBuilt);
            MAISTRIE_ASSERT(state >= 0 && static_cast<size_t>(state) < nodes.size());
            int edge = charToEdge(character);
            MAISTRIE_ASSERT(edge >= 0 && edge < static_cast<int>(AlphabetSize));
            return nodes[static_cast<size_t>(state)].next[edge];
        }

        template <typename Container>
        [[nodiscard]] uint64_t countTotalMatches(const Container& text) const {
            MAISTRIE_ASSERT(isBuilt);
            uint64_t total = 0;
            int32_t state = 0;
            for (auto character : text) {
                state = step(state, character);
                total += static_cast<uint64_t>(nodes[static_cast<size_t>(state)].matchCount);
            }
            return total;
        }

        template <typename Container>
        [[nodiscard]] core::FastVector<size_t> countEachPattern(const Container& text) const {
            MAISTRIE_ASSERT(isBuilt);
            core::FastVector<size_t> visits(nodes.size(), 0);
            int32_t state = 0;
            for (auto character : text) {
                state = step(state, character);
                ++visits[static_cast<size_t>(state)];
            }

            for (size_t index = bfsOrder.size(); index > 0; --index) {
                int32_t nodeIndex = bfsOrder[index - 1];
                int32_t fail = nodes[static_cast<size_t>(nodeIndex)].link;
                visits[static_cast<size_t>(fail)] += visits[static_cast<size_t>(nodeIndex)];
            }

            core::FastVector<size_t> counts(patternEndNodes.size());
            for (size_t index = 0; index < patternEndNodes.size(); ++index) {
                counts[index] = visits[static_cast<size_t>(patternEndNodes[index])];
            }
            return counts;
        }

        [[nodiscard]] size_t stateCount() const noexcept {
            return nodes.size();
        }

        [[nodiscard]] size_t patternCount() const noexcept {
            return patternEndNodes.size();
        }

        [[nodiscard]] const Node& operator[](size_t state) const noexcept {
            MAISTRIE_ASSERT(state < nodes.size());
            return nodes[state];
        }

        void compact() {
            MAISTRIE_ASSERT(isBuilt);
            if (isCompacted) {
                return;
            }

            size_t nodeCount = nodes.size();
            core::FastVector<int32_t> newIndex(nodeCount);
            newIndex[0] = 0;
            for (size_t index = 0; index < bfsOrder.size(); ++index) {
                newIndex[static_cast<size_t>(bfsOrder[index])] = static_cast<int32_t>(index + 1);
            }

            core::FastVector<Node> compacted;
            compacted.reserve(nodeCount);
            compacted.pushBack(nodes[0]);
            for (size_t index = 0; index < bfsOrder.size(); ++index) {
                compacted.pushBack(nodes[static_cast<size_t>(bfsOrder[index])]);
            }

            for (size_t index = 0; index < nodeCount; ++index) {
                Node& node = compacted[index];
                for (size_t edge = 0; edge < AlphabetSize; ++edge) {
                    node.next[edge] = newIndex[static_cast<size_t>(node.next[edge])];
                }
                node.link = newIndex[static_cast<size_t>(node.link)];
                if (node.exitLink != -1) {
                    node.exitLink = newIndex[static_cast<size_t>(node.exitLink)];
                }
            }
            for (size_t index = 0; index < patternEndNodes.size(); ++index) {
                patternEndNodes[index] = newIndex[static_cast<size_t>(patternEndNodes[index])];
            }
            for (size_t index = 0; index < bfsOrder.size(); ++index) {
                bfsOrder[index] = static_cast<int32_t>(index + 1);
            }
            nodes = std::move(compacted);
            isCompacted = true;
        }

        void clear() {
            nodes.clear();
            nodes.emplaceBack();
            bfsOrder.clear();
            patternEndNodes.clear();
            isBuilt = false;
            isCompacted = false;
        }
    };

} // namespace string
} // namespace maistrie

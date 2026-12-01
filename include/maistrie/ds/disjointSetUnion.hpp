#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include <cstddef>
#include <cstdint>
#include <utility>

namespace maistrie {
    namespace ds {

        class DisjointSetUnion {
          private:
            size_t componentCount;
            core::FastVector<int32_t> data;

          public:
            explicit DisjointSetUnion(size_t count) : componentCount(count), data(count, -1) {}

            size_t find(size_t node) {
                MAISTRIE_ASSERT(node < data.size());
                size_t root = node;
                while (data[root] >= 0) {
                    root = static_cast<size_t>(data[root]);
                }
                while (node != root) {
                    size_t next = static_cast<size_t>(data[node]);
                    data[node] = static_cast<int32_t>(root);
                    node = next;
                }
                return root;
            }

            bool merge(size_t first, size_t second) {
                first = find(first);
                second = find(second);
                if (first == second) {
                    return false;
                }
                if (data[first] > data[second]) {
                    std::swap(first, second);
                }
                data[first] += data[second];
                data[second] = static_cast<int32_t>(first);
                --componentCount;
                return true;
            }

            bool same(size_t first, size_t second) {
                return find(first) == find(second);
            }

            size_t size(size_t node) {
                return static_cast<size_t>(-data[find(node)]);
            }

            size_t components() const noexcept {
                return componentCount;
            }
        };

    } // namespace ds
} // namespace maistrie

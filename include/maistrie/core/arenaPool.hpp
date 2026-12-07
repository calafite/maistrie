#pragma once

#include "arena.hpp"
#include "assert.hpp"
#include "fastVector.hpp"
#include <cstddef>
#include <cstdint>
#include <new>
#include <type_traits>
#include <utility>

namespace maistrie {
namespace core {

    template <typename Type, uint32_t BlockBits = 12>
    class ArenaPool {
    public:
        static_assert(BlockBits >= 1 && BlockBits <= 20, "BlockBits must be in [1, 20]");

        using Handle = uint32_t;

        static constexpr Handle invalidHandle = UINT32_MAX;

    private:
        static constexpr size_t BLOCK_SIZE = static_cast<size_t>(1) << BlockBits;
        static constexpr size_t BLOCK_MASK = BLOCK_SIZE - 1;

        FastVector<Type*> blocks;
        size_t sizeValue = 0;

    public:
        ArenaPool() = default;
        ArenaPool(const ArenaPool&) = delete;
        ArenaPool& operator=(const ArenaPool&) = delete;
        ArenaPool(ArenaPool&&) = delete;
        ArenaPool& operator=(ArenaPool&&) = delete;

        ~ArenaPool() {
            clear();
        }

        template <typename... Arguments>
        Handle emplace(Arguments&&... arguments) {
            MAISTRIE_ASSERT(sizeValue < invalidHandle);
            if ((sizeValue & BLOCK_MASK) == 0 && (sizeValue >> BlockBits) == blocks.size()) {
                blocks.pushBack(
                    static_cast<Type*>(arena::allocate(BLOCK_SIZE * sizeof(Type), alignof(Type)))
                );
            }
            new (&blocks[sizeValue >> BlockBits][sizeValue & BLOCK_MASK])
                Type(std::forward<Arguments>(arguments)...);
            return static_cast<Handle>(sizeValue++);
        }

        Type& operator[](Handle handle) {
            MAISTRIE_ASSERT(handle < sizeValue);
            return blocks[handle >> BlockBits][handle & BLOCK_MASK];
        }

        const Type& operator[](Handle handle) const {
            MAISTRIE_ASSERT(handle < sizeValue);
            return blocks[handle >> BlockBits][handle & BLOCK_MASK];
        }

        size_t size() const noexcept {
            return sizeValue;
        }

        bool empty() const noexcept {
            return sizeValue == 0;
        }

        void clear() noexcept {
            if constexpr (!std::is_trivially_destructible_v<Type>) {
                for (size_t index = 0; index < sizeValue; ++index) {
                    blocks[index >> BlockBits][index & BLOCK_MASK].~Type();
                }
            }
            sizeValue = 0;
        }
    };

} // namespace core
} // namespace maistrie

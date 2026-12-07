#pragma once

#include "assert.hpp"
#include <cstdint>
#include <cstdlib>

#if defined(__GNUC__) || defined(__clang__)
    #define MAISTRIE_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
    #define MAISTRIE_UNLIKELY(x) (x)
#endif

namespace maistrie {
namespace arena {

    class Chunk {
    public:
        Chunk* next;
        size_t size;
        char* data() {
            return reinterpret_cast<char*>(this + 1);
        }
    };

    inline Chunk* head = nullptr;
    inline Chunk* current = nullptr;
    inline char* pointer = nullptr;
    inline char* end = nullptr;
    inline bool active = false;
    inline size_t scopeDepth = 0;

    inline uintptr_t min_address = UINTPTR_MAX;
    inline uintptr_t max_address = 0;

    [[gnu::noinline]] inline void addChunk(size_t minimum) {
        size_t size = 1024 * 1024;
        if (current)
            size = current->size * 2;
        if (size < minimum)
            size = minimum;

        Chunk* chunk = static_cast<Chunk*>(std::malloc(sizeof(Chunk) + size));
        chunk->next = current ? current->next : nullptr;
        chunk->size = size;

        if (current)
            current->next = chunk;
        else
            head = chunk;
        current = chunk;

        uintptr_t chunk_start = reinterpret_cast<uintptr_t>(chunk->data());
        uintptr_t chunk_end = chunk_start + size;
        if (chunk_start < min_address)
            min_address = chunk_start;
        if (chunk_end > max_address)
            max_address = chunk_end;
    }

    [[gnu::noinline]] inline void* allocate_slow_path(size_t size, size_t alignment) {
        if (current && current->next && current->next->size >= size + alignment) {
            current = current->next;
        } else {
            addChunk(size + alignment);
        }
        pointer = current->data();
        end = pointer + current->size;

        uintptr_t aligned =
            (reinterpret_cast<uintptr_t>(pointer) + alignment - 1) & ~(alignment - 1);
        pointer = reinterpret_cast<char*>(aligned + size);
        return reinterpret_cast<void*>(aligned);
    }

    inline void* allocate(size_t size, size_t alignment = 16) noexcept {
        uintptr_t address = reinterpret_cast<uintptr_t>(pointer);
        uintptr_t aligned = (address + alignment - 1) & ~(alignment - 1);

        if (MAISTRIE_UNLIKELY(aligned + size > reinterpret_cast<uintptr_t>(end))) {
            return allocate_slow_path(size, alignment);
        }

        pointer = reinterpret_cast<char*>(aligned + size);
        return reinterpret_cast<void*>(aligned);
    }

    inline void reset() noexcept {
        if (!head)
            return;
        current = head;
        pointer = current->data();
        end = pointer + current->size;
    }

    class Marker {
    private:
        Chunk* chunkValue;
        char* pointerValue;

        friend inline Marker mark() noexcept;
        friend inline void rewind(Marker marker) noexcept;

    public:
        Marker() : chunkValue(nullptr), pointerValue(nullptr) {}
    };

    inline Marker mark() noexcept {
        Marker marker;
        marker.chunkValue = current;
        marker.pointerValue = pointer;
        return marker;
    }

    inline void rewind(Marker marker) noexcept {
        MAISTRIE_ASSERT(active);
        if (!marker.chunkValue) {
            reset();
            return;
        }
        MAISTRIE_ASSERT(
            marker.pointerValue >= marker.chunkValue->data()
            && marker.pointerValue <= marker.chunkValue->data() + marker.chunkValue->size
        );
        current = marker.chunkValue;
        pointer = marker.pointerValue;
        end = current->data() + current->size;
    }

    inline bool contains(void* target) noexcept {
        uintptr_t addr = reinterpret_cast<uintptr_t>(target);
        if (MAISTRIE_UNLIKELY(addr >= min_address && addr < max_address)) {
            for (Chunk* chunk = head; chunk; chunk = chunk->next) {
                if (target >= chunk->data() && target < chunk->data() + chunk->size)
                    return true;
            }
        }
        return false;
    }

    class ScopedArena {
    public:
        ScopedArena() {
            if (scopeDepth++ == 0) {
                active = true;
            }
        }
        ScopedArena(const ScopedArena&) = delete;
        ScopedArena& operator=(const ScopedArena&) = delete;
        ScopedArena(ScopedArena&&) = delete;
        ScopedArena& operator=(ScopedArena&&) = delete;

        ~ScopedArena() {
            MAISTRIE_ASSERT(scopeDepth > 0);
            if (--scopeDepth == 0) {
                active = false;
                reset();
            }
        }
    };

    class ScopedCheckpoint {
    private:
        Marker markerValue;

    public:
        ScopedCheckpoint() : markerValue(mark()) {}
        ScopedCheckpoint(const ScopedCheckpoint&) = delete;
        ScopedCheckpoint& operator=(const ScopedCheckpoint&) = delete;
        ScopedCheckpoint(ScopedCheckpoint&&) = delete;
        ScopedCheckpoint& operator=(ScopedCheckpoint&&) = delete;

        ~ScopedCheckpoint() {
            rewind(markerValue);
        }
    };
} // namespace arena
} // namespace maistrie

#if defined(_WIN32)
    #define MAISTRIE_ALIGNED_ALLOC(alignment, size) _aligned_malloc(size, alignment)
    #define MAISTRIE_ALIGNED_FREE(pointer) _aligned_free(pointer)
#else
    #define MAISTRIE_ALIGNED_ALLOC(alignment, size) std::aligned_alloc(alignment, size)
    #define MAISTRIE_ALIGNED_FREE(pointer) std::free(pointer)
#endif

#define MAISTRIE_ROUND_UP(size, alignment) (((size) + (alignment) - 1) & ~((alignment) - 1))

#define MAISTRIE_MAKE_ARENA_GLOBAL                                                                 \
    void* operator new(size_t size) {                                                              \
        if (maistrie::arena::active)                                                               \
            return maistrie::arena::allocate(size);                                                \
        return std::malloc(size);                                                                  \
    }                                                                                              \
    void* operator new[](size_t size) {                                                            \
        if (maistrie::arena::active)                                                               \
            return maistrie::arena::allocate(size);                                                \
        return std::malloc(size);                                                                  \
    }                                                                                              \
    void* operator new(size_t size, std::align_val_t alignmentValue) {                             \
        size_t alignment = static_cast<size_t>(alignmentValue);                                    \
        if (maistrie::arena::active)                                                               \
            return maistrie::arena::allocate(size, alignment);                                     \
        return MAISTRIE_ALIGNED_ALLOC(alignment, MAISTRIE_ROUND_UP(size, alignment));              \
    }                                                                                              \
    void* operator new[](size_t size, std::align_val_t alignmentValue) {                           \
        size_t alignment = static_cast<size_t>(alignmentValue);                                    \
        if (maistrie::arena::active)                                                               \
            return maistrie::arena::allocate(size, alignment);                                     \
        return MAISTRIE_ALIGNED_ALLOC(alignment, MAISTRIE_ROUND_UP(size, alignment));              \
    }                                                                                              \
    void operator delete(void* pointer) noexcept {                                                 \
        if (!pointer || maistrie::arena::active || maistrie::arena::contains(pointer))             \
            return;                                                                                \
        std::free(pointer);                                                                        \
    }                                                                                              \
    void operator delete[](void* pointer) noexcept {                                               \
        if (!pointer || maistrie::arena::active || maistrie::arena::contains(pointer))             \
            return;                                                                                \
        std::free(pointer);                                                                        \
    }                                                                                              \
    void operator delete(void* pointer, size_t) noexcept {                                         \
        if (!pointer || maistrie::arena::active || maistrie::arena::contains(pointer))             \
            return;                                                                                \
        std::free(pointer);                                                                        \
    }                                                                                              \
    void operator delete[](void* pointer, size_t) noexcept {                                       \
        if (!pointer || maistrie::arena::active || maistrie::arena::contains(pointer))             \
            return;                                                                                \
        std::free(pointer);                                                                        \
    }                                                                                              \
    void operator delete(void* pointer, std::align_val_t) noexcept {                               \
        if (!pointer || maistrie::arena::active || maistrie::arena::contains(pointer))             \
            return;                                                                                \
        MAISTRIE_ALIGNED_FREE(pointer);                                                            \
    }                                                                                              \
    void operator delete[](void* pointer, std::align_val_t) noexcept {                             \
        if (!pointer || maistrie::arena::active || maistrie::arena::contains(pointer))             \
            return;                                                                                \
        MAISTRIE_ALIGNED_FREE(pointer);                                                            \
    }

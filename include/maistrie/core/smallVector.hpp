#pragma once

#include "assert.hpp"
#include <cstddef>
#include <cstring>
#include <new>
#include <type_traits>
#include <utility>

#ifndef MAISTRIE_UNLIKELY
    #if defined(__GNUC__) || defined(__clang__)
        #define MAISTRIE_UNLIKELY(x) __builtin_expect(!!(x), 0)
    #else
        #define MAISTRIE_UNLIKELY(x) (x)
    #endif
#endif

namespace maistrie {
namespace core {

    template <typename Type, size_t InlineCapacity>
    class SmallVector {
    public:
        static_assert(InlineCapacity > 0, "InlineCapacity must be strictly positive");

        using iterator = Type*;
        using const_iterator = const Type*;
        using value_type = Type;

    private:
        alignas(Type) unsigned char inlineStorage[InlineCapacity * sizeof(Type)];
        Type* pointer;
        size_t sizeValue;
        size_t capacityValue;

        inline Type* inlinePointer() noexcept {
            return reinterpret_cast<Type*>(inlineStorage);
        }

        inline bool isInline() noexcept {
            return pointer == inlinePointer();
        }

        static Type* allocateStorage(size_t capacity) {
            if constexpr (alignof(Type) > alignof(std::max_align_t)) {
                return static_cast<Type*>(
                    ::operator new[](capacity * sizeof(Type), std::align_val_t(alignof(Type)))
                );
            } else {
                return static_cast<Type*>(::operator new[](capacity * sizeof(Type)));
            }
        }

        static void deallocateStorage(Type* storage) {
            if constexpr (alignof(Type) > alignof(std::max_align_t)) {
                ::operator delete[](storage, std::align_val_t(alignof(Type)));
            } else {
                ::operator delete[](storage);
            }
        }

        inline void destroyElements() noexcept {
            if constexpr (!std::is_trivially_destructible_v<Type>) {
                for (size_t index = 0; index < sizeValue; ++index) {
                    pointer[index].~Type();
                }
            }
        }

        inline void releaseStorage() noexcept {
            destroyElements();
            if (!isInline()) {
                deallocateStorage(pointer);
            }
            pointer = inlinePointer();
            sizeValue = 0;
            capacityValue = InlineCapacity;
        }

        inline void relocateInto(Type* destination) {
            if constexpr (std::is_trivially_copyable_v<Type>) {
                std::memcpy(
                    static_cast<void*>(destination),
                    static_cast<const void*>(pointer),
                    sizeValue * sizeof(Type)
                );
            } else {
                for (size_t index = 0; index < sizeValue; ++index) {
                    new (&destination[index]) Type(std::move(pointer[index]));
                    pointer[index].~Type();
                }
            }
        }

        inline void copyFrom(const SmallVector& other) {
            if constexpr (std::is_trivially_copyable_v<Type>) {
                std::memcpy(
                    static_cast<void*>(pointer),
                    static_cast<const void*>(other.pointer),
                    other.sizeValue * sizeof(Type)
                );
            } else {
                for (size_t index = 0; index < other.sizeValue; ++index) {
                    new (&pointer[index]) Type(other.pointer[index]);
                }
            }
            sizeValue = other.sizeValue;
        }

        inline void takeFrom(SmallVector& other) {
            if (!other.isInline()) {
                pointer = other.pointer;
                sizeValue = other.sizeValue;
                capacityValue = other.capacityValue;
                other.pointer = other.inlinePointer();
                other.sizeValue = 0;
                other.capacityValue = InlineCapacity;
                return;
            }
            if constexpr (std::is_trivially_copyable_v<Type>) {
                std::memcpy(
                    static_cast<void*>(pointer),
                    static_cast<const void*>(other.pointer),
                    other.sizeValue * sizeof(Type)
                );
            } else {
                for (size_t index = 0; index < other.sizeValue; ++index) {
                    new (&pointer[index]) Type(std::move(other.pointer[index]));
                }
                other.destroyElements();
            }
            sizeValue = other.sizeValue;
            other.sizeValue = 0;
        }

        [[gnu::noinline]] void grow(size_t minimumCapacity = 0) {
            size_t newCapacity = capacityValue * 2;
            if (newCapacity < minimumCapacity) {
                newCapacity = minimumCapacity;
            }
            Type* newPointer = allocateStorage(newCapacity);
            relocateInto(newPointer);
            if (!isInline()) {
                deallocateStorage(pointer);
            }
            pointer = newPointer;
            capacityValue = newCapacity;
        }

        template <typename... Arguments>
        [[gnu::noinline]] Type& growAndEmplace(Arguments&&... arguments) {
            Type value(std::forward<Arguments>(arguments)...);
            grow();
            new (&pointer[sizeValue]) Type(std::move(value));
            return pointer[sizeValue++];
        }

    public:
        SmallVector() noexcept :
            pointer(inlinePointer()), sizeValue(0), capacityValue(InlineCapacity) {}

        SmallVector(const SmallVector& other) :
            pointer(inlinePointer()), sizeValue(0), capacityValue(InlineCapacity) {
            if (other.sizeValue > InlineCapacity) {
                pointer = allocateStorage(other.sizeValue);
                capacityValue = other.sizeValue;
            }
            copyFrom(other);
        }

        SmallVector(SmallVector&& other) noexcept(std::is_nothrow_move_constructible_v<Type>) :
            pointer(inlinePointer()), sizeValue(0), capacityValue(InlineCapacity) {
            takeFrom(other);
        }

        SmallVector& operator=(const SmallVector& other) {
            if (this != &other) {
                destroyElements();
                sizeValue = 0;
                if (other.sizeValue > capacityValue) {
                    if (!isInline()) {
                        deallocateStorage(pointer);
                    }
                    pointer = allocateStorage(other.sizeValue);
                    capacityValue = other.sizeValue;
                }
                copyFrom(other);
            }
            return *this;
        }

        SmallVector& operator=(
            SmallVector&& other
        ) noexcept(std::is_nothrow_move_constructible_v<Type>) {
            if (this != &other) {
                releaseStorage();
                takeFrom(other);
            }
            return *this;
        }

        ~SmallVector() {
            destroyElements();
            if (!isInline()) {
                deallocateStorage(pointer);
            }
        }

        inline void pushBack(const Type& value) {
            if (MAISTRIE_UNLIKELY(sizeValue == capacityValue)) {
                growAndEmplace(value);
                return;
            }
            new (&pointer[sizeValue++]) Type(value);
        }

        inline void pushBack(Type&& value) {
            if (MAISTRIE_UNLIKELY(sizeValue == capacityValue)) {
                growAndEmplace(std::move(value));
                return;
            }
            new (&pointer[sizeValue++]) Type(std::move(value));
        }

        template <typename... Arguments>
        inline Type& emplaceBack(Arguments&&... arguments) {
            if (MAISTRIE_UNLIKELY(sizeValue == capacityValue)) {
                return growAndEmplace(std::forward<Arguments>(arguments)...);
            }
            new (&pointer[sizeValue]) Type(std::forward<Arguments>(arguments)...);
            return pointer[sizeValue++];
        }

        inline void popBack() {
            MAISTRIE_ASSERT(sizeValue > 0);
            --sizeValue;
            if constexpr (!std::is_trivially_destructible_v<Type>) {
                pointer[sizeValue].~Type();
            }
        }

        inline void reserve(size_t newCapacity) {
            if (newCapacity > capacityValue) {
                grow(newCapacity);
            }
        }

        inline void clear() {
            destroyElements();
            sizeValue = 0;
        }

        inline Type& operator[](size_t index) {
            MAISTRIE_ASSERT(index < sizeValue);
            return pointer[index];
        }

        inline const Type& operator[](size_t index) const {
            MAISTRIE_ASSERT(index < sizeValue);
            return pointer[index];
        }

        inline Type& front() {
            MAISTRIE_ASSERT(sizeValue > 0);
            return pointer[0];
        }

        inline const Type& front() const {
            MAISTRIE_ASSERT(sizeValue > 0);
            return pointer[0];
        }

        inline Type& back() {
            MAISTRIE_ASSERT(sizeValue > 0);
            return pointer[sizeValue - 1];
        }

        inline const Type& back() const {
            MAISTRIE_ASSERT(sizeValue > 0);
            return pointer[sizeValue - 1];
        }

        inline Type* data() {
            return pointer;
        }

        inline const Type* data() const {
            return pointer;
        }

        inline iterator begin() {
            return pointer;
        }

        inline iterator end() {
            return pointer + sizeValue;
        }

        inline const_iterator begin() const {
            return pointer;
        }

        inline const_iterator end() const {
            return pointer + sizeValue;
        }

        inline size_t size() const noexcept {
            return sizeValue;
        }

        inline size_t capacity() const noexcept {
            return capacityValue;
        }

        inline bool empty() const noexcept {
            return sizeValue == 0;
        }
    };

} // namespace core
} // namespace maistrie

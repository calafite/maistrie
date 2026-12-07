#pragma once

#include "assert.hpp"
#include <cstddef>
#include <cstring>
#include <new>
#include <type_traits>
#include <utility>

namespace maistrie {
namespace core {

    template <typename Type, size_t Capacity>
    class StaticVector {
    public:
        static_assert(Capacity > 0, "Capacity must be strictly positive");

        using iterator = Type*;
        using const_iterator = const Type*;
        using value_type = Type;

        static constexpr size_t staticCapacity = Capacity;

    private:
        alignas(Type) unsigned char storage[Capacity * sizeof(Type)];
        size_t sizeValue = 0;

        inline Type* elements() noexcept {
            return reinterpret_cast<Type*>(storage);
        }

        inline const Type* elements() const noexcept {
            return reinterpret_cast<const Type*>(storage);
        }

        inline void destroyElements() noexcept {
            if constexpr (!std::is_trivially_destructible_v<Type>) {
                Type* items = elements();
                for (size_t index = 0; index < sizeValue; ++index) {
                    items[index].~Type();
                }
            }
        }

        inline void copyFrom(const StaticVector& other) {
            if constexpr (std::is_trivially_copyable_v<Type>) {
                std::memcpy(
                    static_cast<void*>(storage),
                    static_cast<const void*>(other.storage),
                    other.sizeValue * sizeof(Type)
                );
                sizeValue = other.sizeValue;
            } else {
                Type* items = elements();
                const Type* source = other.elements();
                for (size_t index = 0; index < other.sizeValue; ++index) {
                    new (&items[index]) Type(source[index]);
                    ++sizeValue;
                }
            }
        }

        inline void takeFrom(
            StaticVector& other
        ) noexcept(std::is_nothrow_move_constructible_v<Type>) {
            if constexpr (std::is_trivially_copyable_v<Type>) {
                std::memcpy(
                    static_cast<void*>(storage),
                    static_cast<const void*>(other.storage),
                    other.sizeValue * sizeof(Type)
                );
                sizeValue = other.sizeValue;
            } else {
                Type* items = elements();
                Type* source = other.elements();
                for (size_t index = 0; index < other.sizeValue; ++index) {
                    new (&items[index]) Type(std::move(source[index]));
                    ++sizeValue;
                }
            }
            other.clear();
        }

    public:
        StaticVector() noexcept = default;

        StaticVector(const StaticVector& other) {
            copyFrom(other);
        }

        StaticVector(StaticVector&& other) noexcept(std::is_nothrow_move_constructible_v<Type>) {
            takeFrom(other);
        }

        StaticVector& operator=(const StaticVector& other) {
            if (this != &other) {
                clear();
                copyFrom(other);
            }
            return *this;
        }

        StaticVector& operator=(
            StaticVector&& other
        ) noexcept(std::is_nothrow_move_constructible_v<Type>) {
            if (this != &other) {
                clear();
                takeFrom(other);
            }
            return *this;
        }

        ~StaticVector() {
            destroyElements();
        }

        inline void pushBack(const Type& value) {
            MAISTRIE_ASSERT(sizeValue < Capacity);
            new (&elements()[sizeValue]) Type(value);
            ++sizeValue;
        }

        inline void pushBack(Type&& value) {
            MAISTRIE_ASSERT(sizeValue < Capacity);
            new (&elements()[sizeValue]) Type(std::move(value));
            ++sizeValue;
        }

        template <typename... Arguments>
        inline Type& emplaceBack(Arguments&&... arguments) {
            MAISTRIE_ASSERT(sizeValue < Capacity);
            Type* slot = new (&elements()[sizeValue]) Type(std::forward<Arguments>(arguments)...);
            ++sizeValue;
            return *slot;
        }

        inline void popBack() {
            MAISTRIE_ASSERT(sizeValue > 0);
            --sizeValue;
            if constexpr (!std::is_trivially_destructible_v<Type>) {
                elements()[sizeValue].~Type();
            }
        }

        inline void clear() noexcept {
            destroyElements();
            sizeValue = 0;
        }

        inline Type& operator[](size_t index) {
            MAISTRIE_ASSERT(index < sizeValue);
            return elements()[index];
        }

        inline const Type& operator[](size_t index) const {
            MAISTRIE_ASSERT(index < sizeValue);
            return elements()[index];
        }

        inline Type& front() {
            MAISTRIE_ASSERT(sizeValue > 0);
            return elements()[0];
        }

        inline const Type& front() const {
            MAISTRIE_ASSERT(sizeValue > 0);
            return elements()[0];
        }

        inline Type& back() {
            MAISTRIE_ASSERT(sizeValue > 0);
            return elements()[sizeValue - 1];
        }

        inline const Type& back() const {
            MAISTRIE_ASSERT(sizeValue > 0);
            return elements()[sizeValue - 1];
        }

        inline Type* data() {
            return elements();
        }

        inline const Type* data() const {
            return elements();
        }

        inline iterator begin() {
            return elements();
        }

        inline iterator end() {
            return elements() + sizeValue;
        }

        inline const_iterator begin() const {
            return elements();
        }

        inline const_iterator end() const {
            return elements() + sizeValue;
        }

        inline size_t size() const noexcept {
            return sizeValue;
        }

        constexpr size_t capacity() const noexcept {
            return Capacity;
        }

        inline bool empty() const noexcept {
            return sizeValue == 0;
        }
    };

} // namespace core
} // namespace maistrie

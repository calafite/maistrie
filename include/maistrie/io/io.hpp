#pragma once

#include "../core/assert.hpp"
#include "../core/fastVector.hpp"
#include "../maths/bits.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(_WIN32)
    #include <io.h>
    #define MAISTRIE_READ(buffer, size) _read(0, buffer, static_cast<unsigned int>(size))
    #define MAISTRIE_WRITE(buffer, size) _write(1, buffer, static_cast<unsigned int>(size))
#else
    #include <sys/mman.h>
    #include <sys/stat.h>
    #include <unistd.h>
    #define MAISTRIE_READ(buffer, size) read(0, buffer, size)
    #define MAISTRIE_WRITE(buffer, size) write(1, buffer, size)
#endif

#ifndef MAISTRIE_UNLIKELY
    #if defined(__GNUC__) || defined(__clang__)
        #define MAISTRIE_UNLIKELY(x) __builtin_expect(!!(x), 0)
    #else
        #define MAISTRIE_UNLIKELY(x) (x)
    #endif
#endif

#ifndef MAISTRIE_LIKELY
    #if defined(__GNUC__) || defined(__clang__)
        #define MAISTRIE_LIKELY(x) __builtin_expect(!!(x), 1)
    #else
        #define MAISTRIE_LIKELY(x) (x)
    #endif
#endif

namespace maistrie {
namespace io {
    class Printer {
    public:
        static constexpr size_t BUFFER_SIZE = 1 << 17;

    private:
        char buffer[BUFFER_SIZE];
        char* pointer = buffer;
        char numberLookupTable[200];
        size_t precisionValue = 9;

    public:
        Printer() {
            for (size_t index = 0; index < 100; ++index) {
                numberLookupTable[index * 2] = static_cast<char>('0' + index / 10);
                numberLookupTable[index * 2 + 1] = static_cast<char>('0' + index % 10);
            }
        }

        ~Printer() {
            flush();
        }

        inline void setPrecision(size_t digits) noexcept {
            precisionValue = digits > 18 ? 18 : digits;
        }

        inline void flush() {
            if (pointer != buffer) {
                MAISTRIE_WRITE(buffer, pointer - buffer);
                pointer = buffer;
            }
        }

        inline void putChar(char character) {
            if (MAISTRIE_UNLIKELY(pointer + 1 >= buffer + BUFFER_SIZE))
                flush();
            *pointer++ = character;
        }

        template <typename Type>
        inline std::enable_if_t<std::is_integral_v<Type>, Printer&> operator<<(Type value) {
            if (MAISTRIE_UNLIKELY(pointer + 32 >= buffer + BUFFER_SIZE))
                flush();

            char* p = pointer;
            using UnsignedType = std::make_unsigned_t<Type>;
            UnsignedType unsignedValue = value;

            if constexpr (std::is_signed_v<Type>) {
                if (value < 0) {
                    *p++ = '-';
                    unsignedValue = 0 - unsignedValue;
                }
            }

            if (unsignedValue == 0) {
                *p++ = '0';
                pointer = p;
                return *this;
            }

            char temporary[32];
            size_t index = 32;

            if constexpr (sizeof(Type) > 4) {
                while (unsignedValue >= 1000000000ULL) {
                    uint32_t chunk = static_cast<uint32_t>(unsignedValue % 1000000000ULL);
                    unsignedValue /= 1000000000ULL;
                    for (int i = 0; i < 4; ++i) {
                        index -= 2;
                        uint32_t remainder = chunk % 100;
                        chunk /= 100;
                        temporary[index] = numberLookupTable[remainder * 2];
                        temporary[index + 1] = numberLookupTable[remainder * 2 + 1];
                    }
                    temporary[--index] = static_cast<char>('0' + chunk);
                }
            }

            uint32_t val32 = static_cast<uint32_t>(unsignedValue);

            while (val32 >= 100) {
                index -= 2;
                uint32_t remainder = val32 % 100;
                val32 /= 100;
                temporary[index] = numberLookupTable[remainder * 2];
                temporary[index + 1] = numberLookupTable[remainder * 2 + 1];
            }

            if (val32 < 10) {
                temporary[--index] = static_cast<char>('0' + val32);
            } else {
                index -= 2;
                temporary[index] = numberLookupTable[val32 * 2];
                temporary[index + 1] = numberLookupTable[val32 * 2 + 1];
            }

            while (index - 32) {
                *p++ = temporary[index++];
            }

            pointer = p;
            return *this;
        }

        template <typename Type>
        inline std::enable_if_t<std::is_floating_point_v<Type>, Printer&> operator<<(Type value) {
            if (MAISTRIE_UNLIKELY(std::isnan(value))) {
                return *this << "nan";
            }
            if (MAISTRIE_UNLIKELY(std::isinf(value))) {
                if (value < 0) {
                    return *this << "-inf";
                }
                return *this << "inf";
            }
            if (std::signbit(value)) {
                putChar('-');
                value = -value;
            }

            long double ldValue = static_cast<long double>(value);
            if (MAISTRIE_UNLIKELY(ldValue >= 1e18L)) {
                char formatBuffer[512];
                int length = std::snprintf(
                    formatBuffer,
                    sizeof(formatBuffer),
                    "%.*Lf",
                    static_cast<int>(precisionValue),
                    ldValue
                );
                if (length > 0 && static_cast<size_t>(length) < sizeof(formatBuffer)) {
                    if (MAISTRIE_UNLIKELY(pointer + length >= buffer + BUFFER_SIZE)) {
                        flush();
                    }
                    std::memcpy(pointer, formatBuffer, static_cast<size_t>(length));
                    pointer += length;
                } else if (length > 0) {
                    std::string fallback(static_cast<size_t>(length) + 1, '\0');
                    std::snprintf(
                        fallback.data(),
                        fallback.size(),
                        "%.*Lf",
                        static_cast<int>(precisionValue),
                        ldValue
                    );
                    fallback.pop_back();
                    *this << fallback;
                }
                return *this;
            }

            if (precisionValue == 0) {
                uint64_t rounded = static_cast<uint64_t>(std::round(ldValue));
                return *this << rounded;
            }

            static constexpr uint64_t powerOfTen[] = {
                1ULL,
                10ULL,
                100ULL,
                1000ULL,
                10000ULL,
                100000ULL,
                1000000ULL,
                10000000ULL,
                100000000ULL,
                1000000000ULL,
                10000000000ULL,
                100000000000ULL,
                1000000000000ULL,
                10000000000000ULL,
                100000000000000ULL,
                1000000000000000ULL,
                10000000000000000ULL,
                100000000000000000ULL,
                1000000000000000000ULL
            };

            uint64_t intPart = static_cast<uint64_t>(ldValue);
            uint64_t scale = powerOfTen[precisionValue];
            uint64_t fracPart = static_cast<uint64_t>(
                (ldValue - static_cast<long double>(intPart)) * static_cast<long double>(scale)
                + 0.5L
            );
            if (fracPart >= scale) {
                ++intPart;
                fracPart -= scale;
            }

            *this << intPart;

            if (MAISTRIE_UNLIKELY(pointer + precisionValue + 1 >= buffer + BUFFER_SIZE)) {
                flush();
            }
            *pointer++ = '.';
            char* p = pointer + precisionValue;
            pointer = p;
            size_t remaining = precisionValue;
            while (remaining >= 2) {
                p -= 2;
                uint64_t remainder = fracPart % 100;
                fracPart /= 100;
                p[0] = numberLookupTable[remainder * 2];
                p[1] = numberLookupTable[remainder * 2 + 1];
                remaining -= 2;
            }
            if (remaining == 1) {
                *--p = static_cast<char>('0' + fracPart);
            }
            return *this;
        }

        inline void writeSeq(int start, int step, int count) {
            char* p = pointer;

            for (int i = 0, v = start; i < count; ++i, v += step) {
                if (MAISTRIE_UNLIKELY(p + 11 >= buffer + BUFFER_SIZE)) {
                    pointer = p;
                    flush();
                    p = pointer;
                }

                uint32_t u = static_cast<uint32_t>(v);
                char tmp[12];
                size_t index = 12;

                while (u >= 100) {
                    index -= 2;
                    uint32_t r = u % 100;
                    u /= 100;
                    tmp[index] = numberLookupTable[r * 2];
                    tmp[index + 1] = numberLookupTable[r * 2 + 1];
                }

                if (u >= 10) {
                    index -= 2;
                    tmp[index] = numberLookupTable[u * 2];
                    tmp[index + 1] = numberLookupTable[u * 2 + 1];
                } else {
                    tmp[--index] = static_cast<char>('0' + u);
                }

                while (index < 12) {
                    *p++ = tmp[index++];
                }

                *p++ = ' ';
            }

            pointer = p;
        }

        inline Printer& operator<<(char character) {
            putChar(character);
            return *this;
        }

        inline Printer& operator<<(const char* string) {
            MAISTRIE_ASSERT(string != nullptr);
            size_t len = std::strlen(string);
            if (MAISTRIE_UNLIKELY(pointer + len >= buffer + BUFFER_SIZE)) {
                flush();
                if (len >= BUFFER_SIZE) {
                    MAISTRIE_WRITE(string, len);
                    return *this;
                }
            }
            std::memcpy(pointer, string, len);
            pointer += len;
            return *this;
        }

        inline Printer& operator<<(const std::string& string) {
            size_t len = string.length();
            if (MAISTRIE_UNLIKELY(pointer + len >= buffer + BUFFER_SIZE)) {
                flush();
                if (len >= BUFFER_SIZE) {
                    MAISTRIE_WRITE(string.data(), len);
                    return *this;
                }
            }
            std::memcpy(pointer, string.data(), len);
            pointer += len;
            return *this;
        }

        template <typename Type1, typename Type2>
        inline Printer& operator<<(const std::pair<Type1, Type2>& pair) {
            return *this << pair.first << ' ' << pair.second;
        }

        template <typename Type>
        inline Printer& operator<<(const std::vector<Type>& vector) {
            for (size_t index = 0; index < vector.size(); ++index) {
                *this << vector[index];
                if (index + 1 < vector.size())
                    putChar(' ');
            }
            return *this;
        }

        template <typename Type>
        inline Printer& operator<<(const core::FastVector<Type>& vector) {
            for (size_t index = 0; index < vector.size(); ++index) {
                *this << vector[index];
                if (index + 1 < vector.size())
                    putChar(' ');
            }
            return *this;
        }

        template <typename Type, size_t Size>
        inline Printer& operator<<(const std::array<Type, Size>& array) {
            for (size_t index = 0; index < Size; ++index) {
                *this << array[index];
                if (index + 1 < Size)
                    putChar(' ');
            }
            return *this;
        }
    };

    inline Printer out;

    class Scanner {
    public:
        static constexpr size_t BUFFER_SIZE = 1 << 17;

    private:
        char buffer[BUFFER_SIZE];
        char* pointer = buffer;
        char* end = buffer;
        bool endOfFileFlag = false;
        bool failedFlag = false;
        std::string tokenBuffer;
        char* mappedData = nullptr;
        size_t mappedSize = 0;
        bool isMapped = false;

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        static inline uint64_t loadEight(const char* value) noexcept {
            uint64_t chunk;
            std::memcpy(&chunk, value, 8);
            return chunk;
        }

        static inline uint64_t markNonDigits(uint64_t chunk) noexcept {
            return ((chunk + 0x4646464646464646ULL) | (chunk - 0x3030303030303030ULL))
                & 0x8080808080808080ULL;
        }

        static inline uint32_t parseEightDigits(uint64_t chunk) noexcept {
            chunk = ((chunk & 0x0f0f0f0f0f0f0f0fULL) * 2561ULL) >> 8;
            chunk = ((chunk & 0x00ff00ff00ff00ffULL) * 6553601ULL) >> 16;
            return static_cast<uint32_t>(
                ((chunk & 0x0000ffff0000ffffULL) * 42949672960001ULL) >> 32
            );
        }
#endif

    public:
        Scanner() {
#if !defined(_WIN32)
            struct stat fileStat;
            if (fstat(0, &fileStat) == 0 && S_ISREG(fileStat.st_mode) && fileStat.st_size > 0) {
                void* mapped = mmap(
                    nullptr,
                    static_cast<size_t>(fileStat.st_size),
                    PROT_READ,
                    MAP_PRIVATE,
                    0,
                    0
                );
                if (mapped != MAP_FAILED) {
                    mappedData = static_cast<char*>(mapped);
                    mappedSize = static_cast<size_t>(fileStat.st_size);
                    pointer = mappedData;
                    end = mappedData + mappedSize;
                    isMapped = true;
                }
            }
#endif
        }

        ~Scanner() {
#if !defined(_WIN32)
            if (isMapped && mappedData != nullptr) {
                munmap(mappedData, mappedSize);
            }
#endif
        }

        inline bool reload() {
            if (isMapped) {
                endOfFileFlag = true;
                return false;
            }
            out.flush();
            int result = MAISTRIE_READ(buffer, BUFFER_SIZE);
            if (result <= 0) {
                endOfFileFlag = true;
                return false;
            }
            pointer = buffer;
            end = buffer + result;
            return true;
        }

        inline int getChar() {
            if (MAISTRIE_UNLIKELY(pointer == end)) {
                if (endOfFileFlag || !reload())
                    return EOF;
            }
            return static_cast<unsigned char>(*pointer++);
        }

        inline int skipWhitespace() {
            while (true) {
                char* p = pointer;
                while (p < end && *p <= ' ')
                    ++p;
                pointer = p;
                if (p < end)
                    return static_cast<unsigned char>(*pointer++);
                if (!reload())
                    return EOF;
            }
        }

        explicit operator bool() const {
            return !failedFlag;
        }

        template <typename Type>
        inline std::enable_if_t<std::is_integral_v<Type>, Scanner&> operator>>(Type& value) {
            value = 0;
            int character = skipWhitespace();
            if (MAISTRIE_UNLIKELY(character == EOF)) {
                failedFlag = true;
                return *this;
            }
            failedFlag = false;

            bool negative = false;
            if constexpr (std::is_signed_v<Type>) {
                if (character == '-') {
                    negative = true;
                    character = getChar();
                }
            }

            if (MAISTRIE_UNLIKELY(static_cast<unsigned char>(character - '0') >= 10)) {
                if (character != EOF)
                    --pointer;
                failedFlag = true;
                return *this;
            }

            using UnsignedType = std::make_unsigned_t<Type>;
            UnsignedType unsignedValue = 0;

            if (MAISTRIE_LIKELY(end - pointer >= 32)) {
                unsignedValue = static_cast<UnsignedType>(character - '0');
                char* p = pointer;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
                static constexpr uint32_t powersOfTen[9] =
                    {1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000};
                if constexpr (sizeof(Type) >= 8) {
                    uint64_t chunk = loadEight(p);
                    uint64_t nonDigits = markNonDigits(chunk);
                    if (nonDigits == 0) {
                        unsignedValue = unsignedValue * 100000000ULL + parseEightDigits(chunk);
                        p += 8;
                        chunk = loadEight(p);
                        nonDigits = markNonDigits(chunk);
                        if (nonDigits == 0) {
                            unsignedValue = unsignedValue * 100000000ULL + parseEightDigits(chunk);
                            p += 8;
                        } else {
                            uint32_t digitCount =
                                static_cast<uint32_t>(mathematics::countTrailingZeros(nonDigits))
                                >> 3;
                            if (digitCount != 0) {
                                unsignedValue = unsignedValue * powersOfTen[digitCount]
                                    + parseEightDigits(chunk << (64 - digitCount * 8));
                                p += digitCount;
                            }
                        }
                    } else {
                        uint32_t digitCount =
                            static_cast<uint32_t>(mathematics::countTrailingZeros(nonDigits)) >> 3;
                        if (digitCount != 0) {
                            unsignedValue = unsignedValue * powersOfTen[digitCount]
                                + parseEightDigits(chunk << (64 - digitCount * 8));
                            p += digitCount;
                        }
                    }
                } else if constexpr (sizeof(Type) == 4) {
                    uint64_t chunk = loadEight(p);
                    uint64_t nonDigits = markNonDigits(chunk);
                    if (nonDigits == 0) {
                        unsignedValue = unsignedValue * 100000000U + parseEightDigits(chunk);
                        p += 8;
                    } else {
                        uint32_t digitCount =
                            static_cast<uint32_t>(mathematics::countTrailingZeros(nonDigits)) >> 3;
                        if (digitCount != 0) {
                            unsignedValue = unsignedValue * powersOfTen[digitCount]
                                + parseEightDigits(chunk << (64 - digitCount * 8));
                            p += digitCount;
                        }
                    }
                }
#endif
                while (p < end && static_cast<unsigned char>(*p - '0') < 10) {
                    unsignedValue = static_cast<UnsignedType>(
                        unsignedValue * 10 + static_cast<UnsignedType>(*p - '0')
                    );
                    ++p;
                }
                pointer = p;
                if (MAISTRIE_UNLIKELY(p == end)) {
                    for (character = getChar(); static_cast<unsigned char>(character - '0') < 10;
                         character = getChar()) {
                        unsignedValue = static_cast<UnsignedType>(
                            unsignedValue * 10 + static_cast<UnsignedType>(character - '0')
                        );
                    }
                    if (character != EOF)
                        --pointer;
                }
            } else {
                for (; static_cast<unsigned char>(character - '0') < 10; character = getChar()) {
                    unsignedValue = static_cast<UnsignedType>(
                        unsignedValue * 10 + static_cast<UnsignedType>(character - '0')
                    );
                }
                if (character != EOF)
                    --pointer;
            }

            if constexpr (std::is_signed_v<Type>) {
                value = negative ? static_cast<Type>(0 - unsignedValue)
                                 : static_cast<Type>(unsignedValue);
            } else {
                value = static_cast<Type>(unsignedValue);
            }
            return *this;
        }

        template <typename Type>
        inline std::enable_if_t<std::is_floating_point_v<Type>, Scanner&> operator>>(Type& value) {
            value = static_cast<Type>(0);
            int character = skipWhitespace();
            if (MAISTRIE_UNLIKELY(character == EOF)) {
                failedFlag = true;
                return *this;
            }
            failedFlag = false;

            bool negative = false;
            if (character == '-') {
                negative = true;
                character = getChar();
            } else if (character == '+') {
                character = getChar();
            }

            uint64_t mantissa = 0;
            int32_t significantDigits = 0;
            int32_t decimalExponent = 0;
            bool hasDigits = false;

            while (static_cast<unsigned char>(character - '0') < 10) {
                hasDigits = true;
                uint32_t digit = static_cast<uint32_t>(character - '0');
                if (mantissa != 0 || digit != 0) {
                    if (significantDigits < 18) {
                        mantissa = mantissa * 10 + digit;
                        ++significantDigits;
                    } else {
                        ++decimalExponent;
                    }
                }
                character = getChar();
            }

            if (character == '.') {
                character = getChar();
                while (static_cast<unsigned char>(character - '0') < 10) {
                    hasDigits = true;
                    uint32_t digit = static_cast<uint32_t>(character - '0');
                    if (mantissa != 0 || digit != 0) {
                        if (significantDigits < 18) {
                            mantissa = mantissa * 10 + digit;
                            ++significantDigits;
                            --decimalExponent;
                        }
                    } else {
                        --decimalExponent;
                    }
                    character = getChar();
                }
            }

            if (MAISTRIE_UNLIKELY(!hasDigits)) {
                if (character != EOF)
                    --pointer;
                failedFlag = true;
                return *this;
            }

            if (character == 'e' || character == 'E') {
                character = getChar();
                bool expNegative = false;
                if (character == '-') {
                    expNegative = true;
                    character = getChar();
                } else if (character == '+') {
                    character = getChar();
                }
                int32_t expValue = 0;
                while (static_cast<unsigned char>(character - '0') < 10) {
                    if (expValue < 100000) {
                        expValue = expValue * 10 + (character - '0');
                    }
                    character = getChar();
                }
                decimalExponent += expNegative ? -expValue : expValue;
            }

            if (character != EOF)
                --pointer;

            if (mantissa == 0) {
                value = negative ? -static_cast<Type>(0.0) : static_cast<Type>(0.0);
                return *this;
            }

            long double result = static_cast<long double>(mantissa);
            if (decimalExponent != 0) {
                static constexpr long double positivePowers[] = {1e0L,  1e1L,  1e2L,  1e3L,  1e4L,
                                                                 1e5L,  1e6L,  1e7L,  1e8L,  1e9L,
                                                                 1e10L, 1e11L, 1e12L, 1e13L, 1e14L,
                                                                 1e15L, 1e16L, 1e17L, 1e18L, 1e19L,
                                                                 1e20L, 1e21L, 1e22L};
                if (decimalExponent > 0 && decimalExponent <= 22) {
                    result *= positivePowers[decimalExponent];
                } else if (decimalExponent < 0 && decimalExponent >= -22) {
                    result /= positivePowers[-decimalExponent];
                } else if (decimalExponent > 22) {
                    result *= std::pow(
                        static_cast<long double>(10.0L),
                        static_cast<long double>(decimalExponent)
                    );
                } else {
                    result /= std::pow(
                        static_cast<long double>(10.0L),
                        static_cast<long double>(-decimalExponent)
                    );
                }
            }

            value = negative ? -static_cast<Type>(result) : static_cast<Type>(result);
            return *this;
        }

        inline Scanner& operator>>(char& character) {
            int result = skipWhitespace();
            failedFlag = result == EOF;
            if (result != EOF)
                character = static_cast<char>(result);
            return *this;
        }

        inline std::string_view readToken() {
            int character = skipWhitespace();
            if (MAISTRIE_UNLIKELY(character == EOF)) {
                failedFlag = true;
                return std::string_view();
            }
            failedFlag = false;

            char* start = pointer - 1;
            char* p = pointer;
            while (p < end && *p > ' ')
                ++p;
            pointer = p;

            if (MAISTRIE_LIKELY(p < end || isMapped)) {
                return std::string_view(start, static_cast<size_t>(p - start));
            }

            tokenBuffer.assign(start, static_cast<size_t>(p - start));
            while (reload()) {
                char* sliceStart = pointer;
                p = pointer;
                while (p < end && *p > ' ')
                    ++p;
                tokenBuffer.append(sliceStart, static_cast<size_t>(p - sliceStart));
                pointer = p;
                if (p < end)
                    break;
            }
            return std::string_view(tokenBuffer);
        }

        inline Scanner& operator>>(std::string& string) {
            string.clear();
            std::string_view token = readToken();
            if (!failedFlag)
                string.assign(token.data(), token.size());
            return *this;
        }

        inline Scanner& operator>>(char* string) {
            MAISTRIE_ASSERT(string != nullptr);
            int character = skipWhitespace();
            if (MAISTRIE_UNLIKELY(character == EOF)) {
                *string = '\0';
                failedFlag = true;
                return *this;
            }
            failedFlag = false;

            *string++ = static_cast<char>(character);

            while (true) {
                char* p = pointer;
                char* start = p;
                while (p < end && *p > ' ')
                    ++p;

                size_t len = p - start;
                if (len > 0) {
                    std::memcpy(string, start, len);
                    string += len;
                    pointer = p;
                }

                if (p == end) {
                    if (!reload())
                        break;
                } else {
                    break;
                }
            }
            *string = '\0';
            return *this;
        }

        template <typename Type1, typename Type2>
        inline Scanner& operator>>(std::pair<Type1, Type2>& pair) {
            return *this >> pair.first >> pair.second;
        }

        template <typename Type>
        inline Scanner& operator>>(std::vector<Type>& vector) {
            for (Type& element : vector)
                *this >> element;
            return *this;
        }

        template <typename Type>
        inline Scanner& operator>>(core::FastVector<Type>& vector) {
            for (Type& element : vector)
                *this >> element;
            return *this;
        }

        template <typename Type, size_t Size>
        inline Scanner& operator>>(std::array<Type, Size>& array) {
            for (Type& element : array)
                *this >> element;
            return *this;
        }
    };

    inline Scanner in;

    template <typename... Args>
    inline void read(Args&... arguments) {
        (in >> ... >> arguments);
    }

    template <typename First, typename... Rest>
    inline void print(const First& first, const Rest&... rest) {
        out << first;
        ((out << ' ' << rest), ...);
    }
    inline void print() {}

    template <typename... Args>
    inline void println(const Args&... arguments) {
        print(arguments...);
        out << '\n';
    }
} // namespace io
} // namespace maistrie

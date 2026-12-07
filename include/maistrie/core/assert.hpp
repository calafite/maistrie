#pragma once

#ifdef MAISTRIE_DEBUG
    #include <cassert>
    #define MAISTRIE_ASSERT(x) assert(x)
#else
    #define MAISTRIE_ASSERT(x) static_cast<void>(sizeof((x) ? true : false))
#endif

#ifndef MAISTRIE_LIKELY
    #if defined(__GNUC__) || defined(__clang__)
        #define MAISTRIE_LIKELY(x) __builtin_expect(!!(x), 1)
    #else
        #define MAISTRIE_LIKELY(x) (x)
    #endif
#endif

#ifndef MAISTRIE_UNLIKELY
    #if defined(__GNUC__) || defined(__clang__)
        #define MAISTRIE_UNLIKELY(x) __builtin_expect(!!(x), 0)
    #else
        #define MAISTRIE_UNLIKELY(x) (x)
    #endif
#endif

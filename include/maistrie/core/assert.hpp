#pragma once

#ifdef MAISTRIE_DEBUG
    #include <cassert>
    #define MAISTRIE_ASSERT(x) assert(x)
#else
    #define MAISTRIE_ASSERT(x) static_cast<void>(sizeof((x) ? true : false))
#endif

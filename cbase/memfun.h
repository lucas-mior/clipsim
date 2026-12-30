#include "cbase.h"

#if defined(__INCLUDE_LEVEL__) && (__INCLUDE_LEVEL__ == 0)
#define MEMFUN memcpy
#endif

void
CAT(MEMFUN, 64)(void *dst, void *src, int64 n) {
    if (DEBUGGING) {
        if (n < 0) {
            error("Error: Invalid n = %lld\n", n);
            fatal(EXIT_FAILURE);
        }

        ASSERT_LIST(dst, n);
        ASSERT_LIST(src, n);

        if ((ullong)n >= (ullong)SIZE_MAX) {
            error("Error: n (%lld) is bigger than SIZEMAX\n", n);
            fatal(EXIT_FAILURE);
        }
    }

    if (n <= 0) {
        return;
    }

    MEMFUN(dst, src, (size_t)n);
    return;
}

#undef MEMFUN

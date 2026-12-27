/* This file includes itself, once for each rounding function, with
 * ROUND_FUNCTION and ROUND_SIZE defined. */

#if !defined(ROUND_FUNCTION)

#if !defined(SOME_MATH_C)
#define SOME_MATH_C

#include "cbase.h"

#define ROUND_FUNCTION ceil
#define ROUND_SIZE 64
#include "some_math.c"

#define ROUND_FUNCTION floor
#define ROUND_SIZE 64
#include "some_math.c"

#define ROUND_FUNCTION round
#define ROUND_SIZE 64
#include "some_math.c"

#define ROUND_FUNCTION ceil
#define ROUND_SIZE 32
#include "some_math.c"

#define ROUND_FUNCTION floor
#define ROUND_SIZE 32
#include "some_math.c"

#define ROUND_FUNCTION round
#define ROUND_SIZE 32
#include "some_math.c"

#endif /* SOME_MATH_C */

#else /* defined(ROUND_FUNCTION) */

#if !defined(ROUND_SIZE)
#error "Error: ROUND_SIZE not defined"
#endif

CAT(int, ROUND_SIZE)
CAT(ROUND_FUNCTION, ROUND_SIZE)(double x) {
    double rounded = ROUND_FUNCTION(x);

    if (DEBUGGING) {
        CAT(int, ROUND_SIZE) type = 0;

        if (rounded <= (double)MINOF(type)) {
            error("%f does not fit in int%d.\n", rounded, ROUND_SIZE);
            fatal(EXIT_FAILURE);
        }
        if (rounded >= (double)MAXOF(type)) {
            error("%f does not fit in int%d.\n", rounded, ROUND_SIZE);
            fatal(EXIT_FAILURE);
        }
    }
    return (CAT(int, ROUND_SIZE))rounded;
}

#undef ROUND_FUNCTION
#undef ROUND_SIZE

#endif /* defined(ROUND_FUNCTION) */

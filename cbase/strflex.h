// SPDX-License-Identifier: AGPL
// Copyright (c) 2026 Lucas Mior

#include "cbase.h"

#if defined(__INCLUDE_LEVEL__) && (__INCLUDE_LEVEL__ == 0)
#define STRFLEX_BITS 32
#endif

#if !defined(STRFLEX_BITS)
#error "Error: STRFLEX_BITS not defined"
#endif

#if (STRFLEX_BITS != 8) && (STRFLEX_BITS != 16) && (STRFLEX_BITS != 32)
#error "Error: STRFLEX_BITS must be 8, 16, or 32"
#endif

#define STRFLEX_TYPE       CAT(StrFlex, STRFLEX_BITS)
#define STRFLEX_LIST       CAT(StrFlex, STRFLEX_BITS, List)
#define STRFLEX_LEN_TYPE   CAT(int, STRFLEX_BITS)
#define STRFLEX_LEN_MAX    CAT(INT, STRFLEX_BITS, _MAX)
#define STRFLEX_FN(NAME)   CAT(strflex, STRFLEX_BITS, _, NAME)
#define STRFLEX_ARENA_NAME "strflex" QUOTE(STRFLEX_BITS) "_list"

STRFLEX_TYPE *
STRFLEX_FN(list_push)(STRFLEX_LIST *list, char *value, int32 value_len) {
    STRFLEX_TYPE *string;

    if (value_len < 0) {
        error("Error: Invalid StrFlex%d string length %d.\n",
              STRFLEX_BITS, value_len);
        fatal(EXIT_FAILURE);
    }
#if STRFLEX_BITS < 32
    if (value_len > STRFLEX_LEN_MAX) {
        error("Error: StrFlex%d string length %d exceeds max %d.\n",
              STRFLEX_BITS, value_len, (int32)STRFLEX_LEN_MAX);
        fatal(EXIT_FAILURE);
    }
#endif

    if (list->arena == NULL) {
        list->arena = arena_create(SIZEMB(2), STRFLEX_ARENA_NAME);
    }

    string = xarena_push(list->arena, SIZEOF(*string) + value_len + 1);
    string->len = (STRFLEX_LEN_TYPE)value_len;
    memcpy64(string->data, value, value_len);
    string->data[value_len] = '\0';

    ARRAY_PUSH(list->items, string);
    return string;
}

STRFLEX_TYPE *
STRFLEX_FN(list_printf)(STRFLEX_LIST *list, char *fmt, ...) {
    FmtPlan plan;
    STRFLEX_TYPE *string;
    va_list args;
    va_list args2;
    int32 estimate;
    int32 len;

    if (DEBUGGING) {
        ASSERT_LT(strlen32(fmt), FMT_PLAN_MAX_FORMAT_LEN);
    }

    va_start(args, fmt);
    va_copy(args2, args);
    estimate = fmt_vsnprintf_estimate_plan(&plan, fmt, args);
    va_end(args);

    if (estimate < 0) {
        va_end(args2);
        error("Error formatting \"%s\".", fmt);
        fatal(EXIT_FAILURE);
    }
#if STRFLEX_BITS < 32
    if (estimate > STRFLEX_LEN_MAX) {
        va_end(args2);
        error("Error: StrFlex%d formatted length %d exceeds max %d.\n",
              STRFLEX_BITS, estimate, (int32)STRFLEX_LEN_MAX);
        fatal(EXIT_FAILURE);
    }
#endif

    if (list->arena == NULL) {
        list->arena = arena_create(SIZEMB(2), STRFLEX_ARENA_NAME);
    }

    string = xarena_push(list->arena, SIZEOF(*string) + estimate + 1);
    len = fmt_vsnprintf_planned(&plan, string->data, estimate + 1, args2);
    va_end(args2);

    if (len < 0) {
        error("Error formatting \"%s\".", fmt);
        fatal(EXIT_FAILURE);
    }
#if STRFLEX_BITS < 32
    if (len > STRFLEX_LEN_MAX) {
        error("Error: StrFlex%d formatted length %d exceeds max %d.\n",
              STRFLEX_BITS, len, (int32)STRFLEX_LEN_MAX);
        fatal(EXIT_FAILURE);
    }
#endif

    string->len = (STRFLEX_LEN_TYPE)len;
    ARRAY_PUSH(list->items, string);
    return string;
}

void
STRFLEX_FN(list_destroy)(STRFLEX_LIST *list) {
    if (list == NULL) {
        return;
    }

    ARRAY_FREE(list->items);
    if (list->arena) {
        arena_destroy(list->arena);
    }
    *list = (STRFLEX_LIST){0};

    return;
}

void
STRFLEX_FN(list_clear)(STRFLEX_LIST *list) {
    if (list == NULL) {
        return;
    }

    ARRAY_CLEAR(list->items);
    arena_reset(list->arena);
    return;
}

int32
STRFLEX_FN(list_len)(STRFLEX_LIST *list) {
    if (list == NULL) {
        return 0;
    }

    return ARRAY_LEN(list->items);
}

STRFLEX_TYPE *
STRFLEX_FN(list_at)(STRFLEX_LIST *list, int32 idx) {
    if (list == NULL) {
        return NULL;
    }
    if ((idx < 0) || (idx >= ARRAY_LEN(list->items))) {
        return NULL;
    }

    return list->items[idx];
}

#if !defined(TESTING_strflex) || (0 == TESTING_strflex)
static inline void
STRFLEX_FN(functions_sink)(void) {
    (void)STRFLEX_FN(functions_sink);
    (void)STRFLEX_FN(list_at);
    (void)STRFLEX_FN(list_clear);
    (void)STRFLEX_FN(list_destroy);
    (void)STRFLEX_FN(list_len);
    (void)STRFLEX_FN(list_printf);
    (void)STRFLEX_FN(list_push);
    return;
}
#endif

#undef STRFLEX_BITS
#undef STRFLEX_TYPE
#undef STRFLEX_LIST
#undef STRFLEX_LEN_TYPE
#undef STRFLEX_LEN_MAX
#undef STRFLEX_FN
#undef STRFLEX_ARENA_NAME

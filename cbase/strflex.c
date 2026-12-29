// SPDX-License-Identifier: AGPL
// Copyright (c) 2026 Lucas Mior

#if !defined(STRFLEX_C)
#define STRFLEX_C

#if !defined(TESTING_strflex)
#if defined(__INCLUDE_LEVEL__) && (__INCLUDE_LEVEL__ == 0)
#define TESTING_strflex 1
#else
#define TESTING_strflex 0
#endif
#endif

#include "cbase.h"

StrFlex *
strflex_list_push(StrFlexList *list, char *value, int32 value_len) {
    StrFlex *string;

    if (list->arena == NULL) {
        list->arena = arena_create(SIZEMB(2), "strflex_list");
    }

    string = xarena_push(list->arena, SIZEOF(*string) + value_len + 1);
    string->len = value_len;
    memcpy64(string->data, value, value_len);
    string->data[value_len] = '\0';

    ARRAY_PUSH(list->items, string);
    return string;
}

StrFlex *
strflex_list_printf(StrFlexList *list, char *fmt, ...) {
    FmtPlan plan;
    StrFlex *string;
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

    if (list->arena == NULL) {
        list->arena = arena_create(SIZEMB(2), "strflex_list");
    }

    string = xarena_push(list->arena, SIZEOF(*string) + estimate + 1);
    len = fmt_vsnprintf_planned(&plan, string->data, estimate + 1, args2);
    va_end(args2);

    if (len < 0) {
        error("Error formatting \"%s\".", fmt);
        fatal(EXIT_FAILURE);
    }

    string->len = len;
    ARRAY_PUSH(list->items, string);
    return string;
}

void
strflex_list_destroy(StrFlexList *list) {
    if (list == NULL) {
        return;
    }

    ARRAY_FREE(list->items);
    if (list->arena) {
        arena_destroy(list->arena);
    }
    *list = (StrFlexList){0};

    return;
}

void
strflex_list_clear(StrFlexList *list) {
    if (list == NULL) {
        return;
    }

    ARRAY_CLEAR(list->items);
    arena_reset(list->arena);
    return;
}

int32
strflex_list_len(StrFlexList *list) {
    if (list == NULL) {
        return 0;
    }

    return ARRAY_LEN(list->items);
}

StrFlex *
strflex_list_at(StrFlexList *list, int32 idx) {
    if (list == NULL) {
        return NULL;
    }
    if ((idx < 0) || (idx >= ARRAY_LEN(list->items))) {
        return NULL;
    }

    return list->items[idx];
}

#if 0 == TESTING_strflex
static inline void
strflex_functions_sink(void) {
    (void)strflex_functions_sink;
    (void)strflex_list_at;
    (void)strflex_list_clear;
    (void)strflex_list_destroy;
    (void)strflex_list_len;
    (void)strflex_list_printf;
    (void)strflex_list_push;
    return;
}
#endif

#if TESTING_strflex
#define CBASE_IMPLEMENT
#include "cbase.h"

int
main(void) {
    StrFlexList list = {0};
    StrFlex *pushed;
    StrFlex *formatted;
    int32 count = 0;

    pushed = strflex_list_push(&list, "hello", 5);
    ASSERT_EQ(pushed->data, "hello");
    ASSERT_EQ(pushed->len, 5);
    ASSERT_EQ(pushed->data[pushed->len], 0);

    formatted = strflex_list_printf(&list, "%s %.10s %d%n",
                                           "x", "abc", 7, &count);
    ASSERT_EQ(formatted->data, "x abc 7");
    ASSERT_EQ(formatted->len, 7);
    ASSERT_EQ(count, formatted->len);
    ASSERT_EQ(formatted->data[formatted->len], 0);
    ASSERT_EQ(strflex_list_len(&list), 2);
    ASSERT(strflex_list_at(&list, 0) == pushed);
    ASSERT(strflex_list_at(&list, 1) == formatted);
    ASSERT(strflex_list_at(&list, -1) == NULL);
    ASSERT(strflex_list_at(&list, 2) == NULL);

    strflex_list_clear(&list);
    ASSERT_EQ(strflex_list_len(&list), 0);
    ASSERT(strflex_list_at(&list, 0) == NULL);

    strflex_list_destroy(&list);
    ASSERT_EQ(strflex_list_len(&list), 0);

    exit(EXIT_SUCCESS);
}

#endif

#endif /* STRFLEX_C */

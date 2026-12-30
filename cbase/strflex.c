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

#define STRFLEX_BITS 8
#include "strflex.h"

#define STRFLEX_BITS 16
#include "strflex.h"

#define STRFLEX_BITS 32
#include "strflex.h"

#if TESTING_strflex
#define CBASE_IMPLEMENT
#include "cbase.h"

static void
test_strflex8(void) {
    StrFlex8List list = {0};
    StrFlex8 *lit = SFLIT8("hi");
    StrFlex8 *pushed;
    StrFlex8 *formatted;
    char max_buf[INT8_MAX];
    int32 count = 0;

    ASSERT_EQ(SIZEOF(*lit), 1);
    ASSERT_EQ(lit->len, 2);
    ASSERT_EQ(lit->data, "hi");

    memset(max_buf, 'a', SIZEOF(max_buf));
    pushed = strflex8_list_push(&list, max_buf, INT8_MAX);
    ASSERT_EQ(pushed->len, INT8_MAX);
    ASSERT_EQ(pushed->data[INT8_MAX], 0);
    ASSERT_EQ(pushed->data[0], 'a');
    ASSERT_EQ(pushed->data[INT8_MAX - 1], 'a');

    formatted = strflex8_list_printf(&list, "%s %.10s %d%n",
                                            "x", "abc", 7, &count);
    ASSERT_EQ(formatted->data, "x abc 7");
    ASSERT_EQ(formatted->len, 7);
    ASSERT_EQ(count, formatted->len);
    ASSERT_EQ(formatted->data[formatted->len], 0);
    ASSERT_EQ(strflex8_list_len(&list), 2);
    ASSERT(strflex8_list_at(&list, 0) == pushed);
    ASSERT(strflex8_list_at(&list, 1) == formatted);
    ASSERT(strflex8_list_at(&list, -1) == NULL);
    ASSERT(strflex8_list_at(&list, 2) == NULL);

    strflex8_list_clear(&list);
    ASSERT_EQ(strflex8_list_len(&list), 0);
    ASSERT(strflex8_list_at(&list, 0) == NULL);

    strflex8_list_destroy(&list);
    ASSERT_EQ(strflex8_list_len(&list), 0);
    return;
}

static void
test_strflex16(void) {
    StrFlex16List list = {0};
    StrFlex16 *lit = SFLIT16("hello");
    StrFlex16 *pushed;
    StrFlex16 *formatted;
    int32 count = 0;

    ASSERT_EQ(SIZEOF(*lit), 2);
    ASSERT_EQ(lit->len, 5);
    ASSERT_EQ(lit->data, "hello");

    pushed = strflex16_list_push(&list, "hello", 5);
    ASSERT_EQ(pushed->data, "hello");
    ASSERT_EQ(pushed->len, 5);
    ASSERT_EQ(pushed->data[pushed->len], 0);

    formatted = strflex16_list_printf(&list, "%s %.10s %d%n",
                                             "x", "abc", 7, &count);
    ASSERT_EQ(formatted->data, "x abc 7");
    ASSERT_EQ(formatted->len, 7);
    ASSERT_EQ(count, formatted->len);
    ASSERT_EQ(formatted->data[formatted->len], 0);
    ASSERT_EQ(strflex16_list_len(&list), 2);
    ASSERT(strflex16_list_at(&list, 0) == pushed);
    ASSERT(strflex16_list_at(&list, 1) == formatted);
    ASSERT(strflex16_list_at(&list, -1) == NULL);
    ASSERT(strflex16_list_at(&list, 2) == NULL);

    strflex16_list_clear(&list);
    ASSERT_EQ(strflex16_list_len(&list), 0);
    ASSERT(strflex16_list_at(&list, 0) == NULL);

    strflex16_list_destroy(&list);
    ASSERT_EQ(strflex16_list_len(&list), 0);
    return;
}

static void
test_strflex32(void) {
    StrFlex32List list = {0};
    StrFlex32 *lit = SFLIT32("world");
    StrFlex32 *pushed;
    StrFlex32 *formatted;
    int32 count = 0;

    ASSERT_EQ(SIZEOF(*lit), 4);
    ASSERT_EQ(lit->len, 5);
    ASSERT_EQ(lit->data, "world");

    pushed = strflex32_list_push(&list, "hello", 5);
    ASSERT_EQ(pushed->data, "hello");
    ASSERT_EQ(pushed->len, 5);
    ASSERT_EQ(pushed->data[pushed->len], 0);

    formatted = strflex32_list_printf(&list, "%s %.10s %d%n",
                                             "x", "abc", 7, &count);
    ASSERT_EQ(formatted->data, "x abc 7");
    ASSERT_EQ(formatted->len, 7);
    ASSERT_EQ(count, formatted->len);
    ASSERT_EQ(formatted->data[formatted->len], 0);
    ASSERT_EQ(strflex32_list_len(&list), 2);
    ASSERT(strflex32_list_at(&list, 0) == pushed);
    ASSERT(strflex32_list_at(&list, 1) == formatted);
    ASSERT(strflex32_list_at(&list, -1) == NULL);
    ASSERT(strflex32_list_at(&list, 2) == NULL);

    strflex32_list_clear(&list);
    ASSERT_EQ(strflex32_list_len(&list), 0);
    ASSERT(strflex32_list_at(&list, 0) == NULL);

    strflex32_list_destroy(&list);
    ASSERT_EQ(strflex32_list_len(&list), 0);
    return;
}

int
main(void) {
    test_strflex8();
    test_strflex16();
    test_strflex32();
    exit(EXIT_SUCCESS);
}

#endif

#endif /* STRFLEX_C */

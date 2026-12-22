// SPDX-License-Identifier: AGPL
// Copyright (c) 2026 Lucas Mior

#if !defined(ARRAY_C)
#define ARRAY_C

#if !defined(TESTING_array)
  #if defined(__INCLUDE_LEVEL__) && (__INCLUDE_LEVEL__ == 0)
  #define TESTING_array 1
  #else
  #define TESTING_array 0
  #endif
#endif

#include "cbase.h"

void *
generic_array_init(int32 cap, int64 item_size) {
    union GenericArrayHeader *header;
    int64 size;

    if (cap < 0) {
        cap = 0;
    }

    size = SIZEOF(*header) + cap*item_size;
    header = malloc2(size);
    header->count = 0;
    header->cap = cap;

    return header + 1;
}

void *
generic_array_grow(void *array, int64 item_size) {
    union GenericArrayHeader *header;
    int32 old_cap;
    int32 new_cap;
    int64 old_size;
    int64 new_size;

    if (array) {
        header = ARRAY_HEADER(array);
        if (header->count < header->cap) {
            return array;
        }

        old_cap = header->cap;
        if (old_cap == 0) {
            new_cap = 8;
        } else if (old_cap <= (MAXOF(old_cap)/2)) {
            new_cap = old_cap*2;
        } else {
            error("Array is too large.\n");
            fatal(EXIT_FAILURE);
        }
    } else {
        header = NULL;
        old_cap = 0;
        new_cap = 8;
    }

    if ((MAXOF(new_size)/item_size) < new_cap) {
        error("Array with %d items of size %lld is too much.\n",
              new_cap, item_size);
        fatal(EXIT_FAILURE);
    }

    old_size = SIZEOF(*header) + old_cap*item_size;
    new_size = SIZEOF(*header) + new_cap*item_size;
    header = realloc2(header, old_size, new_size, 1);
    if (array == NULL) {
        header->count = 0;
    }
    header->cap = new_cap;

    return header + 1;
}

static int32
generic_array_next_capacity(int32 old_cap, int32 needed_count) {
    int32 new_cap;

    if (old_cap <= 0) {
        return needed_count;
    }

    new_cap = old_cap;
    while (needed_count > new_cap) {
        if (new_cap > (MAXOF(new_cap)/2)) {
            error("Array is too large.\n");
            fatal(EXIT_FAILURE);
        }
        new_cap *= 2;
    }

    return new_cap;
}

bool
generic_array_reserve(void **array, int32 needed_count, int64 item_size) {
    union GenericArrayHeader *header;
    int32 old_cap;
    int32 old_count;
    int32 new_cap;
    int64 old_size;
    int64 new_size;

    if (array == NULL) {
        return false;
    }
    if (needed_count < 0) {
        return false;
    }
    if (item_size <= 0) {
        return false;
    }
    if (needed_count == 0) {
        return true;
    }
    if (*array == NULL) {
        *array = generic_array_init(needed_count, item_size);
        return true;
    }

    header = ARRAY_HEADER(*array);
    if (needed_count <= header->cap) {
        return true;
    }

    old_cap = header->cap;
    old_count = header->count;
    new_cap = generic_array_next_capacity(old_cap, needed_count);
    if (((MAXOF(new_size) - SIZEOF(*header))/item_size) < new_cap) {
        error("Array with %d items of size %lld is too much.\n",
              new_cap, item_size);
        fatal(EXIT_FAILURE);
    }

    old_size = SIZEOF(*header) + old_cap*item_size;
    new_size = SIZEOF(*header) + new_cap*item_size;
    header = realloc2(header, old_size, new_size, 1);
    header->count = old_count;
    header->cap = new_cap;
    *array = header + 1;

    return true;
}

int32
generic_array_capacity(void *array) {
    if (array == NULL) {
        return 0;
    }

    return ARRAY_HEADER(array)->cap;
}

void
generic_array_set_count(void *array, int32 count) {
    if (array == NULL) {
        return;
    }

    ARRAY_HEADER(array)->count = count;

    return;
}

static inline void
array_sink(void) {
    (void)array_sink;
    (void)generic_array_init;
    (void)generic_array_grow;
    (void)generic_array_reserve;
    (void)generic_array_capacity;
    (void)generic_array_set_count;
    return;
}

#if TESTING_array
#define CBASE_IMPLEMENT
#include "cbase.h"

static void
array_test_reserve_and_counts(void) {
    int32 *items = NULL;
    int32 *other = NULL;
    int32 old_cap;

    ASSERT(ARRAY_RESERVE(items, 3));
    ASSERT(items);
    ASSERT_EQ(ARRAY_LEN(items), 0);
    ASSERT_EQ(ARRAY_CAPACITY(items), 3);

    ARRAY_PUSH(items, 10);
    ARRAY_PUSH(items, 11);
    ARRAY_PUSH(items, 12);
    old_cap = ARRAY_CAPACITY(items);

    ASSERT(ARRAY_RESERVE(items, old_cap + 1));
    ASSERT_EQ(ARRAY_LEN(items), 3);
    ASSERT_GE_VAR(ARRAY_CAPACITY(items), (old_cap + 1));
    ASSERT_EQ(items[0], 10);
    ASSERT_EQ(items[1], 11);
    ASSERT_EQ(items[2], 12);

    ARRAY_SET_COUNT(items, 2);
    ASSERT_EQ(ARRAY_LEN(items), 2);

    ARRAY_INIT_COUNT(other, 4);
    ASSERT(other);
    ASSERT_EQ(ARRAY_LEN(other), 4);
    ASSERT_EQ(ARRAY_CAPACITY(other), 4);

    for (int32 i = 0; i < ARRAY_CAPACITY(other); i += 1) {
        other[i] = 7;
    }
    ARRAY_SET_COUNT(other, 3);
    ARRAY_ZERO(other);
    ASSERT_EQ(ARRAY_LEN(other), 3);
    for (int32 i = 0; i < ARRAY_LEN(other); i += 1) {
        ASSERT_EQ(other[i], 0);
    }
    ASSERT_EQ(other[3], 7);

    ARRAY_FREE(items);
    ARRAY_FREE(other);
    ARRAY_ZERO(other);
    ASSERT(other == NULL);

    return;
}

static void
array_test_push_growth(void) {
    int32 *items = NULL;
    int32 *empty = NULL;
    int32 *reserved = NULL;
    int32 initial_cap;
    int32 pushed;

    pushed = ARRAY_PUSH(items, 10);
    ASSERT_EQ(pushed, 10);
    initial_cap = ARRAY_CAPACITY(items);
    ASSERT_GT(initial_cap, 0);
    for (int32 i = 1; i <= initial_cap; i += 1) {
        ARRAY_PUSH(items, i);
    }
    ASSERT_EQ(ARRAY_LEN(items), initial_cap + 1);
    ASSERT_GT_VAR(ARRAY_CAPACITY(items), initial_cap);
    for (int32 i = 1; i <= initial_cap; i += 1) {
        ASSERT_EQ(items[i], i);
    }

    ARRAY_INIT(empty, 0);
    ARRAY_PUSH(empty, 42);
    ASSERT_EQ(ARRAY_LEN(empty), 1);
    ASSERT_EQ(empty[0], 42);

    ARRAY_INIT(reserved, 4);
    initial_cap = ARRAY_CAPACITY(reserved);
    ARRAY_PUSH(reserved, 11);
    ARRAY_PUSH(reserved, 12);
    ASSERT_EQ(ARRAY_CAPACITY(reserved), initial_cap);
    ASSERT_EQ(ARRAY_LEN(reserved), 2);
    ASSERT_EQ(reserved[0], 11);
    ASSERT_EQ(reserved[1], 12);

    ARRAY_FREE(items);
    ARRAY_FREE(empty);
    ARRAY_FREE(reserved);
    return;
}

int
main(void) {
    array_sink();
    array_test_reserve_and_counts();
    array_test_push_growth();
    exit(EXIT_SUCCESS);
}
#endif

#endif /* ARRAY_C */

// SPDX-License-Identifier: AGPL
// Copyright (c) 2026 Lucas Mior

#if !defined(ASSERTIONS_H)
#define ASSERTIONS_H

#if !defined(TESTING_assert)
#if defined(__INCLUDE_LEVEL__) && (__INCLUDE_LEVEL__ == 0)
#define TESTING_assert 1
#else
#define TESTING_assert 0
#endif
#endif

#include "platform_detection.h"
#include "warnings.h"
#include "libc.h"
#include "primitives.h"
#include "base_macros.h"

#define ASSERT_FP_KIND_NONE    0
#define ASSERT_FP_KIND_FLOAT   1
#define ASSERT_FP_KIND_DOUBLE  2

#define ASSERT_FP_KIND_EXPR(VAR)                                               \
_Generic((VAR),                                                                \
    float:  ASSERT_FP_KIND_FLOAT,                                              \
    double: ASSERT_FP_KIND_DOUBLE,                                             \
    default: ASSERT_FP_KIND_NONE                                               \
)

#if !defined(ASSERT_FLOAT_MAX_ULPS)
#define ASSERT_FLOAT_MAX_ULPS  16ull
#endif
#if !defined(ASSERT_DOUBLE_MAX_ULPS)
#define ASSERT_DOUBLE_MAX_ULPS 16ull
#endif

_Static_assert(SIZEOF(float)*CHAR_BIT == 32,
               "assertions.c ULP comparison requires 32-bit float");
_Static_assert(SIZEOF(double)*CHAR_BIT == 64,
               "assertions.c ULP comparison requires 64-bit double");

void assert_error(char *file, int32, char *func, char *format,
                  ...) ATTR_PRINTF(4, 5);
bool assert_file_contains(char *file, int32, char *func, char *path,
                          char *needle);
bool assert_contains(char *file, int32 line, char *func,
                     char *haystack, int32 haystack_len, char *needle);
bool assert_not_contains(char *file, int32 line, char *func,
                         char *haystack, int32 haystack_len, char *needle);
bool assert_glob_match_impl(char *file, int32 line, char *func,
                            char *string_name, char *glob_name,
                            char *string, int32 string_len,
                            char *glob, int32 glob_len, bool);
bool assert_outside(char *file, int32, char *func, char *pointer_name,
                    char *begin_name, char *end_name, void *pointer,
                    void *begin, void *end);
bool assert_equal_3(char *file, int32 line, char *func, char *name1,
                    char *name2, char *var1, int32 var1_len, char *var2);
bool assert_equal_4(char *file, int32 line, char *func, char *name1,
                    char *name2, char *var1, int32 var1_len,
                    char *var2, int32 var2_len);
bool assert_not_equal_3(char *file, int32 line, char *func, char *name1,
                        char *name2, char *var1, int32 var1_len, char *var2);
bool assert_not_equal_4(char *file, int32 line, char *func, char *name1,
                        char *name2, char *var1, int32 var1_len,
                        char *var2, int32 var2_len);

enum AssertCompareValueKind {
    ASSERT_COMPARE_VALUE_UNSIGNED,
    ASSERT_COMPARE_VALUE_FLOAT,
    ASSERT_COMPARE_VALUE_POINTER,
    ASSERT_COMPARE_VALUE_STRING,
    ASSERT_COMPARE_VALUE_BOOL,
    ASSERT_COMPARE_VALUE_INTEGER,
    ASSERT_COMPARE_VALUE_DOUBLE,
};

enum AssertCompareMode {
    ASSERT_COMPARE_MODE_LESS,
    ASSERT_COMPARE_MODE_LESS_EQUAL,
    ASSERT_COMPARE_MODE_EQUAL,
    ASSERT_COMPARE_MODE_NOT_EQUAL,
    ASSERT_COMPARE_MODE_GREATER,
    ASSERT_COMPARE_MODE_GREATER_EQUAL,
};

typedef struct AssertCompareValue {
    enum AssertCompareValueKind kind;
    union {
        void *pointer;
        char *string;
        bool boolean;
        llong integer;
        ullong unsigned_integer;
        float afloat;
        double adouble;
    };
} AssertCompareValue;

bool assert_compare_strings(enum AssertCompareMode, char *var1, char *var2);
void assert_compare_failure(char *file, int32, char *func,
                            enum AssertCompareMode, char *name1, char *name2,
                            AssertCompareValue var1, AssertCompareValue var2);

#define ASSERT_DECLARE_STRINGS(MODE)                                           \
bool a_strings_##MODE(char *, int32, char *,                                   \
                      char *, char *, char *, char *);

ASSERT_DECLARE_STRINGS(less)
ASSERT_DECLARE_STRINGS(less_equal)
ASSERT_DECLARE_STRINGS(equal)
ASSERT_DECLARE_STRINGS(not_equal)
ASSERT_DECLARE_STRINGS(greater)
ASSERT_DECLARE_STRINGS(greater_equal)

#undef ASSERT_DECLARE_STRINGS

#define ASSERT_DECLARE_POINTERS(MODE)                                          \
bool a_pointers_##MODE(char *, int32, char *,                                  \
                       char *, char *, void *, void *);

ASSERT_DECLARE_POINTERS(less)
ASSERT_DECLARE_POINTERS(less_equal)
ASSERT_DECLARE_POINTERS(equal)
ASSERT_DECLARE_POINTERS(not_equal)
ASSERT_DECLARE_POINTERS(greater)
ASSERT_DECLARE_POINTERS(greater_equal)

#undef ASSERT_DECLARE_POINTERS

#define ASSERT_DECLARE_INTEGERS(SIGN, MODE)                                    \
bool a_both_##SIGN##_##MODE(char *, int32, char *,                             \
                            char *, char *, char *, char *,                    \
                            int32, int32,                                      \
                            SIGN long long, SIGN long long);

ASSERT_DECLARE_INTEGERS(signed, less)
ASSERT_DECLARE_INTEGERS(signed, less_equal)
ASSERT_DECLARE_INTEGERS(signed, equal)
ASSERT_DECLARE_INTEGERS(signed, not_equal)
ASSERT_DECLARE_INTEGERS(signed, greater)
ASSERT_DECLARE_INTEGERS(signed, greater_equal)
ASSERT_DECLARE_INTEGERS(unsigned, less)
ASSERT_DECLARE_INTEGERS(unsigned, less_equal)
ASSERT_DECLARE_INTEGERS(unsigned, equal)
ASSERT_DECLARE_INTEGERS(unsigned, not_equal)
ASSERT_DECLARE_INTEGERS(unsigned, greater)
ASSERT_DECLARE_INTEGERS(unsigned, greater_equal)

#undef ASSERT_DECLARE_INTEGERS

#define ASSERT_DECLARE_SIGN_UNSIGN(MODE)                                       \
bool a_signed_unsigned##MODE(char *, int32, char *,                            \
                             char *, char *, char *, char *,                   \
                             int32, int32, llong, ullong);

ASSERT_DECLARE_SIGN_UNSIGN(less)
ASSERT_DECLARE_SIGN_UNSIGN(less_equal)
ASSERT_DECLARE_SIGN_UNSIGN(equal)
ASSERT_DECLARE_SIGN_UNSIGN(not_equal)
ASSERT_DECLARE_SIGN_UNSIGN(greater)
ASSERT_DECLARE_SIGN_UNSIGN(greater_equal)

#undef ASSERT_DECLARE_SIGN_UNSIGN

#define ASSERT_DECLARE_UNSIGN_SIGN(MODE)                                       \
bool a_unsigned_signed_##MODE(char *, int32, char *,                           \
                              char *, char *, char *, char *,                  \
                              int32, int32, ullong, llong);

ASSERT_DECLARE_UNSIGN_SIGN(less)
ASSERT_DECLARE_UNSIGN_SIGN(less_equal)
ASSERT_DECLARE_UNSIGN_SIGN(equal)
ASSERT_DECLARE_UNSIGN_SIGN(not_equal)
ASSERT_DECLARE_UNSIGN_SIGN(greater)
ASSERT_DECLARE_UNSIGN_SIGN(greater_equal)

#undef ASSERT_DECLARE_UNSIGN_SIGN

#define ASSERT_DECLARE_DOUBLE(MODE)                                            \
bool a_double_##MODE(char *, int32, char *,                                    \
                     char *, char *, char *, char *,                           \
                     int32, int32, double, double);

ASSERT_DECLARE_DOUBLE(less)
ASSERT_DECLARE_DOUBLE(less_equal)
ASSERT_DECLARE_DOUBLE(equal)
ASSERT_DECLARE_DOUBLE(not_equal)
ASSERT_DECLARE_DOUBLE(greater)
ASSERT_DECLARE_DOUBLE(greater_equal)

#undef ASSERT_DECLARE_DOUBLE

#define ASSERT_DECLARE_DOUBLE_CLOSE(MODE)                                      \
bool a_double_##MODE(char *, int32, char *,                                    \
                     char *, char *, char *, char *,                           \
                     int32, int32, int, int, double, double);

ASSERT_DECLARE_DOUBLE_CLOSE(close)
ASSERT_DECLARE_DOUBLE_CLOSE(not_close)

#undef ASSERT_DECLARE_DOUBLE_CLOSE

#define ASSERT_DECLARE_DOUBLE_CLOSE_TOL(MODE)                                  \
bool a_double_##MODE(char *, int32, char *,                                    \
                     char *, char *, char *, char *,                           \
                     int32, int32, double, double, double);

ASSERT_DECLARE_DOUBLE_CLOSE_TOL(close_tol)
ASSERT_DECLARE_DOUBLE_CLOSE_TOL(not_close_tol)

#undef ASSERT_DECLARE_DOUBLE_CLOSE_TOL

#define ASSERT_DECLARE_BOOL(MODE)                                              \
bool a_bool_##MODE(char *, int32, char *,                                      \
                   char *, char *, char *, char *,                             \
                   int32, int32, bool, bool);

ASSERT_DECLARE_BOOL(equal)
ASSERT_DECLARE_BOOL(not_equal)

#undef ASSERT_DECLARE_BOOL

bool a_bool_greater(void *, ...);
bool a_bool_less(void *, ...);
bool a_bool_greater_equal(void *, ...);
bool a_bool_less_equal(void *, ...);

bool UNSUPPORTED_TYPE_FOR_GENERIC_A_FIRST_SIGN(void);
bool UNSUPPORTED_TYPE_FOR_GENERIC_A_FIRST_UNSIGN(void);
bool UNSUPPORTED_TYPE_FOR_GENERIC_A_FIRST_DOUBLE(void);
bool UNSUPPORTED_TYPE_FOR_GENERIC_A_FIRST_BOOL(void);
bool UNSUPPORTED_TYPE_FOR_GENERIC_ASSERT_COMPARE_CHARP(void);
bool UNSUPPORTED_TYPE_FOR_GENERIC_ASSERT_COMPARE_VOIDP(void);
bool UNSUPPORTED_TYPE_FOR_GENERIC_ASSERT_COMPARE(void);

#define ASSERT_TRAP_IF_FALSE(EXPR) do {                                        \
    if (!(EXPR)) {                                                             \
        if (DEBUGGING) {                                                       \
            TRAP();                                                            \
        } else {                                                               \
            UNREACHABLE();                                                     \
        }                                                                      \
    }                                                                          \
} while (0)

#define ASSERT(...) do {                                                       \
    if (!(__VA_ARGS__)) {                                                      \
        if (DEBUGGING) {                                                       \
            assert_error(__FILE__, __LINE__, FUNC__,                           \
                         "%s\n", #__VA_ARGS__);                                \
            TRAP();                                                            \
        } else {                                                               \
            UNREACHABLE();                                                     \
        }                                                                      \
    }                                                                          \
} while (0)

#define ASSERT_FINITE(VAR) do {                                                \
    if (!isfinite(VAR)) {                                                      \
        if (DEBUGGING) {                                                       \
            assert_error(__FILE__, __LINE__, FUNC__,                           \
                         "-inf < (%s == %f) < +inf\n", #VAR, VAR);             \
        } else {                                                               \
            UNREACHABLE();                                                     \
        }                                                                      \
    }                                                                          \
} while (0)

#define ASSERT_INFINITE(VAR) do {                                              \
    if (isfinite(VAR)) {                                                       \
        if (DEBUGGING) {                                                       \
            assert_error(__FILE__, __LINE__, FUNC__,                           \
                         "isfinite(%s = %f)\n", #VAR, VAR);                    \
        } else {                                                               \
            UNREACHABLE();                                                     \
        }                                                                      \
    }                                                                          \
} while (0)

#define ASSERT_STR(NAME) do {                                                  \
    if (NAME##_len < 0 || (!NAME && (NAME##_len > 0))) {                       \
        if (DEBUGGING) {                                                       \
            assert_error(__FILE__, __LINE__, FUNC__,                           \
                         "Invalid char *%s = %.10s, int32 %s_len = %d\n",      \
                         #NAME, NAME, #NAME, NAME##_len);                      \
            TRAP();                                                            \
        } else {                                                               \
            UNREACHABLE();                                                     \
        }                                                                      \
    }                                                                          \
} while (0)

#define ASSERT_LIST(POINTER, COUNT) do {                                       \
    int64 COUNT_ = COUNT;                                                      \
    if ((COUNT_ < 0) || (!POINTER && (COUNT_ > 0))) {                          \
        if (DEBUGGING) {                                                       \
            assert_error(__FILE__, __LINE__, FUNC__,                           \
                         "Invalid list: pointer = %s, count = %s = %lld\n",    \
                         #POINTER, #COUNT, COUNT_);                            \
            TRAP();                                                            \
        } else {                                                               \
            UNREACHABLE();                                                     \
        }                                                                      \
    }                                                                          \
} while (0)

#define ASSERT_NULL(VAR1) do {                                                 \
    void *ASSERT_NULL = VAR1;                                                  \
    if (ASSERT_NULL != NULL) {                                                 \
        if (DEBUGGING) {                                                       \
            assert_error(__FILE__, __LINE__, FUNC__,                           \
                         "%s = %p == NULL\n", #VAR1, ASSERT_NULL);             \
            TRAP();                                                            \
        } else {                                                               \
            UNREACHABLE();                                                     \
        }                                                                      \
    }                                                                          \
} while (0)

#if OS_UNIX
extern sigjmp_buf assert_traps_env;
extern volatile sig_atomic_t assert_traps_caught;

void assert_traps_install(char *file, int32, char *func);
void assert_traps_restore(char *file, int32, char *func);

#define ASSERT_TRAPS(BLOCK) do {                                               \
    assert_traps_install(__FILE__, __LINE__, FUNC__);                          \
    if (sigsetjmp(assert_traps_env, 1) == 0) {                                 \
        BLOCK;                                                                 \
        assert_traps_restore(__FILE__, __LINE__, FUNC__);                      \
        assert_error(__FILE__, __LINE__, FUNC__,                               \
                     "Code block did not trap: %s\n", #BLOCK);                 \
        exit(EXIT_FAILURE);                                                    \
    }                                                                          \
    assert_traps_restore(__FILE__, __LINE__, FUNC__);                          \
    ASSERT(assert_traps_caught);                                               \
} while (0)
#else
#define ASSERT_TRAPS(BLOCK) do {                                               \
    assert_error(__FILE__, __LINE__, FUNC__,                                   \
                 "ASSERT_TRAPS is only supported on Unix.\n");                 \
    exit(EXIT_FAILURE);                                                        \
} while (0)
#endif

#define ASSERT_FILE_CONTAINS(PATH, NEEDLE) ASSERT_TRAP_IF_FALSE(               \
    assert_file_contains(__FILE__, __LINE__, FUNC__,                           \
                         PATH, NEEDLE))

#define ASSERT_CONTAINS(H, H_LEN, N) ASSERT_TRAP_IF_FALSE(                     \
    assert_contains(__FILE__, __LINE__, FUNC__, H, H_LEN, N))

#define ASSERT_NOT_CONTAINS(H, H_LEN, N) ASSERT_TRAP_IF_FALSE(                 \
    assert_not_contains(__FILE__, __LINE__, FUNC__, H, H_LEN, N))

#define ASSERT_GLOB_MATCH_2(STRING, GLOB) ASSERT_TRAP_IF_FALSE(                \
    assert_glob_match_impl(__FILE__, __LINE__, FUNC__,                         \
                           #STRING, #GLOB,                                     \
                           STRING, strlen32(STRING),                           \
                           GLOB, strlen32(GLOB),                               \
                           true))
#define ASSERT_GLOB_MATCH_3(STRING, STR_LEN, GLOB) ASSERT_TRAP_IF_FALSE(       \
    assert_glob_match_impl(__FILE__, __LINE__, FUNC__,                         \
                           #STRING, #GLOB,                                     \
                           STRING, STR_LEN,                                    \
                           GLOB, strlen32(GLOB),                               \
                           true))
#define ASSERT_GLOB_MATCH(...)                                                 \
    SELECT_ON_NUM_ARGS(ASSERT_GLOB_MATCH_, __VA_ARGS__)

#define ASSERT_GLOB_NO_MATCH_2(STRING, GLOB) ASSERT_TRAP_IF_FALSE(             \
    assert_glob_match_impl(__FILE__, __LINE__, FUNC__,                         \
                           #STRING, #GLOB,                                     \
                           STRING, strlen32(STRING),                           \
                           GLOB, strlen32(GLOB),                               \
                           false))
#define ASSERT_GLOB_NO_MATCH_3(STRING, STR_LEN, GLOB) ASSERT_TRAP_IF_FALSE(    \
    assert_glob_match_impl(__FILE__, __LINE__, FUNC__,                         \
                           #STRING, #GLOB,                                     \
                           STRING, STR_LEN,                                    \
                           GLOB, strlen32(GLOB),                               \
                           false))
#define ASSERT_GLOB_NO_MATCH(...)                                              \
    SELECT_ON_NUM_ARGS(ASSERT_GLOB_NO_MATCH_, __VA_ARGS__)

#define ASSERT_OUTSIDE(POINTER, BEGIN, END) do {                               \
    void *ASSERT_OUTSIDE_POINTER = (void *)(uintptr)(POINTER);                 \
    void *ASSERT_OUTSIDE_BEGIN = (void *)(uintptr)(BEGIN);                     \
    void *ASSERT_OUTSIDE_END = (void *)(uintptr)(END);                         \
    ASSERT_TRAP_IF_FALSE(                                                      \
        assert_outside(__FILE__, __LINE__, FUNC__,                             \
                       #POINTER, #BEGIN, #END,                                 \
                       ASSERT_OUTSIDE_POINTER,                                 \
                       ASSERT_OUTSIDE_BEGIN, ASSERT_OUTSIDE_END));             \
} while (0)

#define ASSERT_BETWEEN(X, MIN_LIMIT, MAX_LIMIT) do {                           \
    enum Type type = TYPEID(X);                                                \
    if (((X) < (MIN_LIMIT)) || ((X) > (MAX_LIMIT))) {                          \
        if (DEBUGGING) {                                                       \
            assert_error(__FILE__, __LINE__, FUNC__,                           \
                         "[%s%d]%s = %s between [%lld, %lld]\n",               \
                         typename(type), typebits(type), #X, S_(X),            \
                         (llong)(MIN_LIMIT), (llong)(MAX_LIMIT));              \
            TRAP();                                                            \
        } else {                                                               \
            UNREACHABLE();                                                     \
        }                                                                      \
    }                                                                          \
} while (0)

#define A_BOTH_SIGN(MODE, VAR1, VAR2, TYPE1, TYPE2)                            \
    a_both_signed_##MODE(__FILE__, __LINE__, FUNC__,                           \
                         #VAR1, QUOTE(VAR2),                                   \
                         typename(TYPE1), typename(TYPE2),                     \
                         typebits(TYPE1), typebits(TYPE2),                     \
                         (llong)(VAR1), (llong)(VAR2))

#define A_SIGN_UNSIGN(MODE, VAR1, VAR2, TYPE1, TYPE2)                          \
    a_signed_unsigned##MODE(__FILE__, __LINE__, FUNC__,                        \
                            #VAR1, QUOTE(VAR2),                                \
                            typename(TYPE1), typename(TYPE2),                  \
                            typebits(TYPE1), typebits(TYPE2),                  \
                            (llong)(VAR1), (ullong)(VAR2))

#if CHAR_MIN < 0
#define A_CHAR_FOR_SIGN(MODE, VAR1, VAR2, TYPE1)                               \
    A_BOTH_SIGN(MODE, VAR1, VAR2, TYPE1, TYPE_CHAR)

#define A_CHAR_FOR_UNSIGN(MODE, VAR1, VAR2, TYPE1)                             \
    A_UNSIGN_SIGN(MODE, VAR1, VAR2, TYPE1, TYPE_CHAR)

#define A_FIRST_CHAR(MODE, VAR1, VAR2)                                         \
    A_FIRST_SIGN(MODE, VAR1, VAR2, TYPE_CHAR)
#else
#define A_CHAR_FOR_SIGN(MODE, VAR1, VAR2, TYPE1)                               \
    A_SIGN_UNSIGN(MODE, VAR1, VAR2, TYPE1, TYPE_CHAR)

#define A_CHAR_FOR_UNSIGN(MODE, VAR1, VAR2, TYPE1)                             \
    A_BOTH_UNSIGN(MODE, VAR1, VAR2, TYPE1, TYPE_CHAR)

#define A_FIRST_CHAR(MODE, VAR1, VAR2)                                         \
    A_FIRST_UNSIGN(MODE, VAR1, VAR2, TYPE_CHAR)
#endif

#define A_FIRST_SIGN(MODE, VAR1, VAR2, TYPE1)                                  \
_Generic((VAR2),                                                               \
    char:    A_CHAR_FOR_SIGN(MODE, VAR1, VAR2, TYPE1),                         \
    schar:   A_BOTH_SIGN(MODE,     VAR1, VAR2, TYPE1, TYPE_SCHAR  ),           \
    short:   A_BOTH_SIGN(MODE,     VAR1, VAR2, TYPE1, TYPE_SHORT  ),           \
    int:     A_BOTH_SIGN(MODE,     VAR1, VAR2, TYPE1, TYPE_INT    ),           \
    long:    A_BOTH_SIGN(MODE,     VAR1, VAR2, TYPE1, TYPE_LONG   ),           \
    llong:   A_BOTH_SIGN(MODE,     VAR1, VAR2, TYPE1, TYPE_LLONG  ),           \
    uchar:   A_SIGN_UNSIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_UCHAR  ),           \
    ushort:  A_SIGN_UNSIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_USHORT ),           \
    uint:    A_SIGN_UNSIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_UINT   ),           \
    ulong:   A_SIGN_UNSIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_ULONG  ),           \
    ullong:  A_SIGN_UNSIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_ULLONG ),           \
    float:   A_BOTH_DOUBLE(MODE,   VAR1, VAR2, TYPE1, TYPE_FLOAT  ),           \
    double:  A_BOTH_DOUBLE(MODE,   VAR1, VAR2, TYPE1, TYPE_DOUBLE ),           \
    default: UNSUPPORTED_TYPE_FOR_GENERIC_A_FIRST_SIGN()                       \
)
#define A_BOTH_UNSIGN(MODE, VAR1, VAR2, TYPE1, TYPE2)                          \
    a_both_unsigned_##MODE(__FILE__, __LINE__, FUNC__,                         \
                           #VAR1, QUOTE(VAR2),                                 \
                           typename(TYPE1), typename(TYPE2),                   \
                           typebits(TYPE1), typebits(TYPE2),                   \
                           (ullong)(VAR1), (ullong)(VAR2))

#define A_UNSIGN_SIGN(MODE, VAR1, VAR2, TYPE1, TYPE2)                          \
    a_unsigned_signed_##MODE(__FILE__, __LINE__, FUNC__,                       \
                             #VAR1, QUOTE(VAR2),                               \
                             typename(TYPE1), typename(TYPE2),                 \
                             typebits(TYPE1), typebits(TYPE2),                 \
                             (ullong)(VAR1), (llong)(VAR2))

#define A_FIRST_UNSIGN(MODE, VAR1, VAR2, TYPE1)                                \
_Generic((VAR2),                                                               \
    char:    A_CHAR_FOR_UNSIGN(MODE, VAR1, VAR2, TYPE1),                       \
    schar:   A_UNSIGN_SIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_SCHAR  ),           \
    short:   A_UNSIGN_SIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_SHORT  ),           \
    int:     A_UNSIGN_SIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_INT    ),           \
    long:    A_UNSIGN_SIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_LONG   ),           \
    llong:   A_UNSIGN_SIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_LLONG  ),           \
    uchar:   A_BOTH_UNSIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_UCHAR  ),           \
    ushort:  A_BOTH_UNSIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_USHORT ),           \
    uint:    A_BOTH_UNSIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_UINT   ),           \
    ulong:   A_BOTH_UNSIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_ULONG  ),           \
    ullong:  A_BOTH_UNSIGN(MODE,   VAR1, VAR2, TYPE1, TYPE_ULLONG ),           \
    float:   A_BOTH_DOUBLE(MODE,   VAR1, VAR2, TYPE1, TYPE_FLOAT  ),           \
    double:  A_BOTH_DOUBLE(MODE,   VAR1, VAR2, TYPE1, TYPE_DOUBLE ),           \
    default: UNSUPPORTED_TYPE_FOR_GENERIC_A_FIRST_UNSIGN()                     \
)
#define A_BOTH_DOUBLE(MODE, VAR1, VAR2, TYPE1, TYPE2)                          \
    a_double_##MODE(__FILE__, __LINE__, FUNC__,                                \
                    #VAR1, QUOTE(VAR2),                                        \
                    typename(TYPE1), typename(TYPE2),                          \
                    typebits(TYPE1), typebits(TYPE2),                          \
                    DOUBLE_GET(VAR1, TYPE1), DOUBLE_GET(VAR2, TYPE2))

#define A_FIRST_DOUBLE(MODE, VAR1, VAR2, TYPE1)                                \
_Generic((VAR2),                                                               \
    char:    A_BOTH_DOUBLE(MODE, VAR1, VAR2, TYPE1, TYPE_CHAR   ),             \
    schar:   A_BOTH_DOUBLE(MODE, VAR1, VAR2, TYPE1, TYPE_SCHAR  ),             \
    short:   A_BOTH_DOUBLE(MODE, VAR1, VAR2, TYPE1, TYPE_SHORT  ),             \
    int:     A_BOTH_DOUBLE(MODE, VAR1, VAR2, TYPE1, TYPE_INT    ),             \
    long:    A_BOTH_DOUBLE(MODE, VAR1, VAR2, TYPE1, TYPE_LONG   ),             \
    llong:   A_BOTH_DOUBLE(MODE, VAR1, VAR2, TYPE1, TYPE_LLONG  ),             \
    uchar:   A_BOTH_DOUBLE(MODE, VAR1, VAR2, TYPE1, TYPE_UCHAR  ),             \
    ushort:  A_BOTH_DOUBLE(MODE, VAR1, VAR2, TYPE1, TYPE_USHORT ),             \
    uint:    A_BOTH_DOUBLE(MODE, VAR1, VAR2, TYPE1, TYPE_UINT   ),             \
    ulong:   A_BOTH_DOUBLE(MODE, VAR1, VAR2, TYPE1, TYPE_ULONG  ),             \
    ullong:  A_BOTH_DOUBLE(MODE, VAR1, VAR2, TYPE1, TYPE_ULLONG ),             \
    float:   A_BOTH_DOUBLE(MODE, VAR1, VAR2, TYPE1, TYPE_FLOAT  ),             \
    double:  A_BOTH_DOUBLE(MODE, VAR1, VAR2, TYPE1, TYPE_DOUBLE ),             \
    default: UNSUPPORTED_TYPE_FOR_GENERIC_A_FIRST_DOUBLE()                     \
)
#define A_FIRST_BOOL(MODE, VAR1, VAR2, TYPE1)                                  \
_Generic((VAR2),                                                               \
    bool: a_bool_##MODE(__FILE__, __LINE__, FUNC__,                            \
                        #VAR1, QUOTE(VAR2),                                    \
                        typename(TYPE1), typename(TYPE_BOOL),                  \
                        typebits(TYPE1), typebits(TYPE_BOOL),                  \
                        (VAR1), (VAR2)),                                       \
    default: UNSUPPORTED_TYPE_FOR_GENERIC_A_FIRST_BOOL()                       \
)
#define A_POINTERS(MODE, VAR1, VAR2)                                           \
    a_pointers_##MODE(__FILE__, __LINE__, FUNC__,                              \
                      #VAR1, QUOTE(VAR2),                                      \
                      (void *)(uintptr)(VAR1),                                 \
                      (void *)(uintptr)(VAR2))

#if GODBOLT
#define ASSERT_COMPARE(MODE, VAR1, VAR2)                                       \
    (void)VAR1;                                                                \
    (void)VAR2
#else
#define ASSERT_COMPARE(MODE, VAR1, VAR2) ASSERT_TRAP_IF_FALSE(                 \
  _Generic((VAR1),                                                             \
    void *: _Generic((VAR2),                                                   \
        char *: A_POINTERS(MODE, VAR1, VAR2),                                  \
        void *: A_POINTERS(MODE, VAR1, VAR2),                                  \
        default:                                                               \
            UNSUPPORTED_TYPE_FOR_GENERIC_ASSERT_COMPARE_VOIDP()                \
    ),                                                                         \
    char *: _Generic((VAR2),                                                   \
        char *: a_strings_##MODE(__FILE__, __LINE__, FUNC__,                   \
                                 #VAR1, QUOTE(VAR2),                           \
                                 (char *)(uintptr)(VAR1),                      \
                                 (char *)(uintptr)(VAR2)),                     \
        void *: A_POINTERS(MODE, VAR1, VAR2),                                  \
        default:                                                               \
            UNSUPPORTED_TYPE_FOR_GENERIC_ASSERT_COMPARE_CHARP()                \
    ),                                                                         \
    char:    A_FIRST_CHAR(MODE,   VAR1, VAR2),                                 \
    schar:   A_FIRST_SIGN(MODE,   VAR1, VAR2, TYPE_SCHAR  ),                   \
    short:   A_FIRST_SIGN(MODE,   VAR1, VAR2, TYPE_SHORT  ),                   \
    int:     A_FIRST_SIGN(MODE,   VAR1, VAR2, TYPE_INT    ),                   \
    long:    A_FIRST_SIGN(MODE,   VAR1, VAR2, TYPE_LONG   ),                   \
    llong:   A_FIRST_SIGN(MODE,   VAR1, VAR2, TYPE_LLONG  ),                   \
    uchar:   A_FIRST_UNSIGN(MODE, VAR1, VAR2, TYPE_UCHAR  ),                   \
    ushort:  A_FIRST_UNSIGN(MODE, VAR1, VAR2, TYPE_USHORT ),                   \
    uint:    A_FIRST_UNSIGN(MODE, VAR1, VAR2, TYPE_UINT   ),                   \
    ulong:   A_FIRST_UNSIGN(MODE, VAR1, VAR2, TYPE_ULONG  ),                   \
    ullong:  A_FIRST_UNSIGN(MODE, VAR1, VAR2, TYPE_ULLONG ),                   \
    float:   A_FIRST_DOUBLE(MODE, VAR1, VAR2, TYPE_FLOAT  ),                   \
    double:  A_FIRST_DOUBLE(MODE, VAR1, VAR2, TYPE_DOUBLE ),                   \
    bool:    A_FIRST_BOOL(MODE,   VAR1, VAR2, TYPE_BOOL),                      \
    default: UNSUPPORTED_TYPE_FOR_GENERIC_ASSERT_COMPARE()                     \
  )                                                                            \
)
#endif

#if CHAR_MIN < 0
#define ASSERT_COMPARE_CHAR_KIND ASSERT_COMPARE_VALUE_INTEGER
#define ASSERT_COMPARE_CHAR_MEMBER integer
#else
#define ASSERT_COMPARE_CHAR_KIND ASSERT_COMPARE_VALUE_UNSIGNED
#define ASSERT_COMPARE_CHAR_MEMBER unsigned_integer
#endif

// Keep the two generic selections independent, not nested. The first selects
// the kind and the second selects the storage lvalue without evaluating VAR.
#define ASSERT_COMPARE_KIND(VAR)                                               \
    _Generic((VAR),                                                            \
        void *: ASSERT_COMPARE_VALUE_POINTER,                                  \
        char *: ASSERT_COMPARE_VALUE_STRING,                                   \
        bool: ASSERT_COMPARE_VALUE_BOOL,                                       \
        char: ASSERT_COMPARE_CHAR_KIND,                                        \
        schar: ASSERT_COMPARE_VALUE_INTEGER,                                   \
        short: ASSERT_COMPARE_VALUE_INTEGER,                                   \
        int: ASSERT_COMPARE_VALUE_INTEGER,                                     \
        long: ASSERT_COMPARE_VALUE_INTEGER,                                    \
        llong: ASSERT_COMPARE_VALUE_INTEGER,                                   \
        uchar: ASSERT_COMPARE_VALUE_UNSIGNED,                                  \
        ushort: ASSERT_COMPARE_VALUE_UNSIGNED,                                 \
        uint: ASSERT_COMPARE_VALUE_UNSIGNED,                                   \
        ulong: ASSERT_COMPARE_VALUE_UNSIGNED,                                  \
        ullong: ASSERT_COMPARE_VALUE_UNSIGNED,                                 \
        float: ASSERT_COMPARE_VALUE_FLOAT,                                     \
        double: ASSERT_COMPARE_VALUE_DOUBLE)

#define ASSERT_COMPARE_MEMBER(VALUE, VAR)                                      \
    _Generic((VAR),                                                            \
        void *: (VALUE).pointer,                                               \
        char *: (VALUE).string,                                                \
        bool: (VALUE).boolean,                                                 \
        char: (VALUE).ASSERT_COMPARE_CHAR_MEMBER,                              \
        schar: (VALUE).integer,                                                \
        short: (VALUE).integer,                                                \
        int: (VALUE).integer,                                                  \
        long: (VALUE).integer,                                                 \
        llong: (VALUE).integer,                                                \
        uchar: (VALUE).unsigned_integer,                                       \
        ushort: (VALUE).unsigned_integer,                                      \
        uint: (VALUE).unsigned_integer,                                        \
        ulong: (VALUE).unsigned_integer,                                       \
        ullong: (VALUE).unsigned_integer,                                      \
        float: (VALUE).afloat,                                                 \
        double: (VALUE).adouble)

#define ASSERT_COMPARE_KIND_IS(KIND, NAME)                                     \
    ((enum AssertCompareValueKind)(KIND) == ASSERT_COMPARE_VALUE_##NAME)

#define ASSERT_COMPARE_NORMAL_KIND(KIND)                                       \
    (ASSERT_COMPARE_KIND_IS(KIND, UNSIGNED)                                    \
     ? ASSERT_COMPARE_VALUE_INTEGER                                            \
     : ASSERT_COMPARE_KIND_IS(KIND, FLOAT)                                     \
     ? ASSERT_COMPARE_VALUE_DOUBLE                                             \
     : (enum AssertCompareValueKind)(KIND))

#define ASSERT_COMPARE_NORMALIZE(VALUE, VAR, RAW_KIND, KIND) do {              \
    (VALUE).kind = (enum AssertCompareValueKind)(KIND);                        \
    ASSERT_COMPARE_MEMBER(VALUE, VAR) = (VAR);                                 \
    if (ASSERT_COMPARE_KIND_IS(RAW_KIND, UNSIGNED)) {                          \
        if ((VALUE).unsigned_integer > LLONG_MAX) {                            \
            if (DEBUGGING) {                                                   \
                assert_error(__FILE__, __LINE__, FUNC__,                       \
                             "%s = %llu is larger than LLONG_MAX\n",           \
                             #VAR, (VALUE).unsigned_integer);                  \
                TRAP();                                                        \
            } else {                                                           \
                UNREACHABLE();                                                 \
            }                                                                  \
        }                                                                      \
        (VALUE).integer = (llong)(VALUE).unsigned_integer;                     \
    } else if (ASSERT_COMPARE_KIND_IS(RAW_KIND, FLOAT)) {                      \
        (VALUE).adouble = (double)(VALUE).afloat;                              \
    }                                                                          \
} while (0)

#define ASSERT_COMPARE_IS_NUMBER(KIND)                                         \
    (ASSERT_COMPARE_KIND_IS(KIND, INTEGER)                                     \
     || ASSERT_COMPARE_KIND_IS(KIND, DOUBLE))

#define ASSERT_COMPARE_IS_POINTER(KIND)                                        \
    (ASSERT_COMPARE_KIND_IS(KIND, POINTER)                                     \
     || ASSERT_COMPARE_KIND_IS(KIND, STRING))

#define ASSERT_COMPARE_AS_DOUBLE(VALUE, KIND)                                  \
    (ASSERT_COMPARE_KIND_IS(KIND, INTEGER)                                     \
     ? (double)(VALUE).integer                                                 \
     : (VALUE).adouble)

#define ASSERT_COMPARE_AS_POINTER(VALUE, KIND)                                 \
    (ASSERT_COMPARE_KIND_IS(KIND, STRING)                                      \
     ? (void *)(VALUE).string                                                  \
     : (VALUE).pointer)

#define ASSERT_COMPARE_OP_LESS <
#define ASSERT_COMPARE_OP_LESS_EQUAL <=
#define ASSERT_COMPARE_OP_EQUAL ==
#define ASSERT_COMPARE_OP_NOT_EQUAL !=
#define ASSERT_COMPARE_OP_GREATER >
#define ASSERT_COMPARE_OP_GREATER_EQUAL >=

// The actual comparisons must remain visible at the assertion site so that
// compilers and static analyzers can constrain the original operands.
#define ASSERT_COMPARE_NORMALIZED_TEXT(MODE, VAR1, VAR2, TEXT1, TEXT2) do {    \
    enum {                                                                     \
        ASSERT_LEFT_RAW = ASSERT_COMPARE_KIND(VAR1),                           \
        ASSERT_RIGHT_RAW = ASSERT_COMPARE_KIND(VAR2),                          \
        ASSERT_LEFT_KIND = ASSERT_COMPARE_NORMAL_KIND(ASSERT_LEFT_RAW),        \
        ASSERT_RIGHT_KIND = ASSERT_COMPARE_NORMAL_KIND(ASSERT_RIGHT_RAW),      \
    };                                                                         \
    AssertCompareValue ASSERT_LEFT;                                            \
    AssertCompareValue ASSERT_RIGHT;                                           \
    bool ASSERT_MATCH;                                                         \
    ASSERT_COMPARE_NORMALIZE(ASSERT_LEFT, VAR1,                                \
                             ASSERT_LEFT_RAW, ASSERT_LEFT_KIND);               \
    ASSERT_COMPARE_NORMALIZE(ASSERT_RIGHT, VAR2,                               \
                             ASSERT_RIGHT_RAW, ASSERT_RIGHT_KIND);             \
    if (ASSERT_COMPARE_KIND_IS(ASSERT_LEFT_KIND, INTEGER)                      \
        && ASSERT_COMPARE_KIND_IS(ASSERT_RIGHT_KIND, INTEGER)) {               \
        ASSERT_MATCH = ASSERT_LEFT.integer ASSERT_COMPARE_OP_##MODE            \
                       ASSERT_RIGHT.integer;                                   \
    } else if (ASSERT_COMPARE_IS_NUMBER(ASSERT_LEFT_KIND)                      \
               && ASSERT_COMPARE_IS_NUMBER(ASSERT_RIGHT_KIND)) {               \
        ASSERT_MATCH = ASSERT_COMPARE_AS_DOUBLE(ASSERT_LEFT, ASSERT_LEFT_KIND) \
                       ASSERT_COMPARE_OP_##MODE                                \
                       ASSERT_COMPARE_AS_DOUBLE(ASSERT_RIGHT,                  \
                                                ASSERT_RIGHT_KIND);            \
    } else if (ASSERT_COMPARE_KIND_IS(ASSERT_LEFT_KIND, STRING)                \
               && ASSERT_COMPARE_KIND_IS(ASSERT_RIGHT_KIND, STRING)) {         \
        ASSERT_MATCH = assert_compare_strings(ASSERT_COMPARE_MODE_##MODE,      \
                                              ASSERT_LEFT.string,              \
                                              ASSERT_RIGHT.string);            \
    } else if (ASSERT_COMPARE_IS_POINTER(ASSERT_LEFT_KIND)                     \
               && ASSERT_COMPARE_IS_POINTER(ASSERT_RIGHT_KIND)) {              \
        ASSERT_MATCH = (uintptr)ASSERT_COMPARE_AS_POINTER(ASSERT_LEFT,         \
                                                          ASSERT_LEFT_KIND)    \
                       ASSERT_COMPARE_OP_##MODE                                \
                       (uintptr)ASSERT_COMPARE_AS_POINTER(ASSERT_RIGHT,        \
                                                          ASSERT_RIGHT_KIND);  \
    } else if (ASSERT_COMPARE_KIND_IS(ASSERT_LEFT_KIND, BOOL)                  \
               && ASSERT_COMPARE_KIND_IS(ASSERT_RIGHT_KIND, BOOL)) {           \
        ASSERT_MATCH = ((ASSERT_COMPARE_MODE_##MODE                            \
                         == ASSERT_COMPARE_MODE_EQUAL)                         \
                        || (ASSERT_COMPARE_MODE_##MODE                         \
                            == ASSERT_COMPARE_MODE_NOT_EQUAL))                 \
                       && (ASSERT_LEFT.boolean ASSERT_COMPARE_OP_##MODE        \
                           ASSERT_RIGHT.boolean);                              \
    } else {                                                                   \
        ASSERT_MATCH = false;                                                  \
    }                                                                          \
    if (!ASSERT_MATCH) {                                                       \
        if (DEBUGGING) {                                                       \
            assert_compare_failure(__FILE__, __LINE__, FUNC__,                 \
                                   ASSERT_COMPARE_MODE_##MODE,                 \
                                   TEXT1, TEXT2,                               \
                                   ASSERT_LEFT, ASSERT_RIGHT);                 \
            TRAP();                                                            \
        } else {                                                               \
            UNREACHABLE();                                                     \
        }                                                                      \
    }                                                                          \
} while (0)

#define ASSERT_COMPARE_NORMALIZED(MODE, VAR1, VAR2)                            \
    ASSERT_COMPARE_NORMALIZED_TEXT(MODE, VAR1, VAR2, #VAR1, QUOTE(VAR2))

#if GODBOLT
#define ASSERT_COMPARE_CONST(MODE, VAR1, VAR2)                                 \
    (void)VAR1;                                                                \
    (void)VAR2
#else
#if CC_GCC || CC_CLANG || CC_TCC
#define ASSERT_COMPARE_CONST(MODE, VAR1, VAR2) do {                            \
    _Static_assert(__builtin_constant_p(VAR2),                                 \
                   "assertion RHS must be constant; use the _VAR form");       \
    ASSERT_COMPARE_NORMALIZED(MODE, VAR1, VAR2);                               \
} while (0)
#else
#define ASSERT_COMPARE_CONST(MODE, VAR1, VAR2)                                 \
    ASSERT_COMPARE_NORMALIZED(MODE, VAR1, VAR2)
#endif
#endif

#if CC_GCC || CC_CLANG
  #define ASSERT_DIAGNOSTIC_PUSH() do {                                        \
      _Pragma("GCC diagnostic push")                                           \
      _Pragma("GCC diagnostic ignored \"-Waddress\"")                          \
      _Pragma("GCC diagnostic ignored \"-Wpedantic\"")                         \
  } while (0)
  #define ASSERT_DIAGNOSTIC_POP() do {                                         \
      _Pragma("GCC diagnostic pop")                                            \
  } while (0)
  #define ASSERT_COMPARE_VAR_DIAGNOSTIC(MODE, VAR1, VAR2) do {                 \
      ASSERT_DIAGNOSTIC_PUSH();                                                \
      ASSERT_COMPARE(MODE, VAR1, VAR2);                                        \
      ASSERT_DIAGNOSTIC_POP();                                                 \
  } while (0)
  #define ASSERT_DOUBLE_CLOSE_ULPS_DIAGNOSTIC(MODE, VAR1, VAR2) do {           \
      ASSERT_DIAGNOSTIC_PUSH();                                                \
      ASSERT_DOUBLE_CLOSE_ULPS(MODE, VAR1, VAR2);                              \
      ASSERT_DIAGNOSTIC_POP();                                                 \
  } while (0)
  #define ASSERT_DOUBLE_CLOSE_TOL_DIAGNOSTIC(MODE, VAR1, VAR2, TOL) do {       \
      ASSERT_DIAGNOSTIC_PUSH();                                                \
      ASSERT_DOUBLE_CLOSE_TOL(MODE, VAR1, VAR2, TOL);                          \
      ASSERT_DIAGNOSTIC_POP();                                                 \
  } while (0)
  #define ASSERT_LT_VAR(VAR1, VAR2)                                            \
      ASSERT_COMPARE_VAR_DIAGNOSTIC(less, VAR1, VAR2)
  #define ASSERT_LE_VAR(VAR1, VAR2)                                            \
      ASSERT_COMPARE_VAR_DIAGNOSTIC(less_equal, VAR1, VAR2)
  #define ASSERT_GT_VAR(VAR1, VAR2)                                            \
      ASSERT_COMPARE_VAR_DIAGNOSTIC(greater, VAR1, VAR2)
  #define ASSERT_GE_VAR(VAR1, VAR2)                                            \
      ASSERT_COMPARE_VAR_DIAGNOSTIC(greater_equal, VAR1, VAR2)
#else
  #define ASSERT_LT_VAR(VAR1, VAR2)                                            \
      ASSERT_COMPARE(less, VAR1, VAR2)
  #define ASSERT_LE_VAR(VAR1, VAR2)                                            \
      ASSERT_COMPARE(less_equal, VAR1, VAR2)
  #define ASSERT_GT_VAR(VAR1, VAR2)                                            \
      ASSERT_COMPARE(greater, VAR1, VAR2)
  #define ASSERT_GE_VAR(VAR1, VAR2)                                            \
      ASSERT_COMPARE(greater_equal, VAR1, VAR2)
#endif

#define ASSERT_COMPARE_ENUM(MODE, VAR, EXPECTED, TEXT) do {                   \
    enum { ASSERT_ENUM_KIND = ASSERT_COMPARE_KIND(VAR) };                     \
    _Static_assert(ASSERT_COMPARE_KIND_IS(ASSERT_ENUM_KIND, INTEGER)          \
                   || ASSERT_COMPARE_KIND_IS(ASSERT_ENUM_KIND, UNSIGNED),     \
                   "enum assertion requires an integer operand");             \
    AssertCompareValue ASSERT_ACTUAL;                                         \
    ullong ASSERT_ENUM_VALUE;                                                 \
    ASSERT_ACTUAL.kind = (enum AssertCompareValueKind)ASSERT_ENUM_KIND;       \
    ASSERT_COMPARE_MEMBER(ASSERT_ACTUAL, VAR) = (VAR);                        \
    ASSERT_ENUM_VALUE =                                                       \
        ASSERT_COMPARE_KIND_IS(ASSERT_ENUM_KIND, UNSIGNED)                    \
        ? ASSERT_ACTUAL.unsigned_integer                                      \
        : (ullong)ASSERT_ACTUAL.integer;                                      \
    if (!(ASSERT_ENUM_VALUE ASSERT_COMPARE_OP_##MODE (ullong)(EXPECTED))) {   \
        if (DEBUGGING) {                                                      \
            CAT(EXPECTED, _assert_failure)(__FILE__, __LINE__, FUNC__,        \
                                           TEXT, ASSERT_COMPARE_MODE_##MODE,  \
                                           ASSERT_ACTUAL);                    \
            TRAP();                                                           \
        } else {                                                              \
            UNREACHABLE();                                                    \
        }                                                                     \
    }                                                                         \
} while (0)

#define ASSERT_EQ_ENUM(VAR, EXPECTED)                                         \
    ASSERT_COMPARE_ENUM(EQUAL, VAR, EXPECTED, #VAR)

#define ASSERT_NE_ENUM(VAR, EXPECTED)                                         \
    ASSERT_COMPARE_ENUM(NOT_EQUAL, VAR, EXPECTED, #VAR)

// Requires all the bits of a named mask, or of names joined with |, without
// parentheses. NONE requires an empty set.
#define ASSERT_FLAG(VAR, FLAG) do {                                           \
    enum { ASSERT_FLAG_KIND = ASSERT_COMPARE_KIND(VAR) };                     \
    _Static_assert(ASSERT_COMPARE_KIND_IS(ASSERT_FLAG_KIND, INTEGER)          \
                   || ASSERT_COMPARE_KIND_IS(ASSERT_FLAG_KIND, UNSIGNED),     \
                   "flag assertion requires an integer operand");             \
    ullong ASSERT_FLAGS = (ullong)(VAR);                                      \
    if ((FLAG) ? (ASSERT_FLAGS & (ullong)(FLAG)) != (ullong)(FLAG)            \
               : ASSERT_FLAGS != 0) {                                         \
        if (DEBUGGING) {                                                      \
            /* The suffix joins the last name, whose handler reports FLAG. */ \
            (void)(CAT(FLAG, _flag_failure)(__FILE__, __LINE__, FUNC__,       \
                                            #VAR, ASSERT_FLAGS, #FLAG));      \
            TRAP();                                                           \
        } else {                                                              \
            UNREACHABLE();                                                    \
        }                                                                     \
    }                                                                         \
} while (0)

#define ASSERT_EQ_2(VAR1, VAR2)                                                \
    ASSERT_COMPARE_NORMALIZED(EQUAL, VAR1, VAR2)
#define ASSERT_NE_2(VAR1, VAR2)                                                \
    ASSERT_COMPARE_NORMALIZED(NOT_EQUAL, VAR1, VAR2)
#define ASSERT_LT(VAR1, VAR2)                                                  \
    ASSERT_COMPARE_CONST(LESS, VAR1, VAR2)
#define ASSERT_LE(VAR1, VAR2)                                                  \
    ASSERT_COMPARE_CONST(LESS_EQUAL, VAR1, VAR2)
#define ASSERT_GT(VAR1, VAR2)                                                  \
    ASSERT_COMPARE_CONST(GREATER, VAR1, VAR2)
#define ASSERT_GE(VAR1, VAR2)                                                  \
    ASSERT_COMPARE_CONST(GREATER_EQUAL, VAR1, VAR2)

#define ASSERT_EQ_CALL_2(TEXT1, TEXT2, VAR1, VAR2)                             \
    ASSERT_COMPARE_NORMALIZED_TEXT(EQUAL, VAR1, VAR2, TEXT1, TEXT2)

#define ASSERT_EQ_CALL_3(TEXT1, TEXT2, VAR1, VAR1_LEN, VAR2) do {              \
    char *ASSERT_EQ1 = VAR1;                                                   \
    int32 ASSERT_EQ1_LEN = VAR1_LEN;                                           \
    char *ASSERT_EQ2 = VAR2;                                                   \
    ASSERT_TRAP_IF_FALSE(                                                      \
        assert_equal_3(__FILE__, __LINE__, FUNC__,                             \
                       #VAR1, QUOTE(VAR2),                                     \
                       ASSERT_EQ1, ASSERT_EQ1_LEN,                             \
                       ASSERT_EQ2));                                           \
} while (0)

#define ASSERT_EQ_CALL_4(TEXT1, TEXT2, VAR1, VAR1_LEN, VAR2, VAR2_LEN) do {    \
    char *ASSERT_EQ1 = VAR1;                                                   \
    int32 ASSERT_EQ1_LEN = VAR1_LEN;                                           \
    char *ASSERT_EQ2 = VAR2;                                                   \
    int32 ASSERT_EQ2_LEN = VAR2_LEN;                                           \
    ASSERT_TRAP_IF_FALSE(                                                      \
        assert_equal_4(__FILE__, __LINE__, FUNC__,                             \
                       #VAR1, QUOTE(VAR2),                                     \
                       ASSERT_EQ1, ASSERT_EQ1_LEN,                             \
                       ASSERT_EQ2, ASSERT_EQ2_LEN));                           \
} while (0)

// Capture expression text before dispatch expands operand macros.
#define ASSERT_EQ(VAR1, ...)                                                   \
    CAT_SELECT(ASSERT_EQ_CALL_, NUM_ARGS(VAR1, __VA_ARGS__))(                  \
        #VAR1, #__VA_ARGS__, VAR1, __VA_ARGS__)

#define RUN(...) do {                                                          \
    int32 status_run = (__VA_ARGS__);                                          \
    if (status_run != 0) {                                                     \
        assert_error(__FILE__, __LINE__, FUNC__,                               \
                     "Error running '%s': code=%d.\n",                         \
                     #__VA_ARGS__, status_run);                                \
        exit(EXIT_FAILURE);                                                    \
    }                                                                          \
} while (0)

#define ASSERT_NE_CALL_2(VAR1, VAR2) ASSERT_NE_2(VAR1, VAR2)

#define ASSERT_NE_CALL_3(VAR1, VAR1_LEN, VAR2) do {                            \
    char *ASSERT_NE1 = VAR1;                                                   \
    int32 ASSERT_NE1_LEN = VAR1_LEN;                                           \
    char *ASSERT_NE2 = VAR2;                                                   \
    ASSERT_TRAP_IF_FALSE(                                                      \
        assert_not_equal_3(__FILE__, __LINE__, FUNC__,                         \
                           #VAR1, QUOTE(VAR2),                                 \
                           ASSERT_NE1, ASSERT_NE1_LEN,                         \
                           ASSERT_NE2));                                       \
} while (0)

#define ASSERT_NE_CALL_4(VAR1, VAR1_LEN, VAR2, VAR2_LEN) do {                  \
    char *ASSERT_NE1 = VAR1;                                                   \
    int32 ASSERT_NE1_LEN = VAR1_LEN;                                           \
    char *ASSERT_NE2 = VAR2;                                                   \
    int32 ASSERT_NE2_LEN = VAR2_LEN;                                           \
    ASSERT_TRAP_IF_FALSE(                                                      \
        assert_not_equal_4(__FILE__, __LINE__, FUNC__,                         \
                           #VAR1, QUOTE(VAR2),                                 \
                           ASSERT_NE1, ASSERT_NE1_LEN,                         \
                           ASSERT_NE2, ASSERT_NE2_LEN)                         \
    );                                                                         \
} while (0)

#define ASSERT_NE(...)                                                         \
    SELECT_ON_NUM_ARGS(ASSERT_NE_CALL_, __VA_ARGS__)

#define ASSERT_DOUBLE_CLOSE_TYPES(VAR1, VAR2)                                  \
    _Static_assert(ASSERT_FP_KIND_EXPR(VAR1) != ASSERT_FP_KIND_NONE,           \
                   "first closeness operand must be float or double");         \
    _Static_assert(ASSERT_FP_KIND_EXPR(VAR2) != ASSERT_FP_KIND_NONE,           \
                   "second closeness operand must be float or double")

#define ASSERT_DOUBLE_CLOSE_ULPS(MODE, VAR1, VAR2) do {                        \
    ASSERT_DOUBLE_CLOSE_TYPES(VAR1, VAR2);                                     \
    ASSERT_TRAP_IF_FALSE(                                                      \
        a_double_##MODE(__FILE__, __LINE__, FUNC__, #VAR1, QUOTE(VAR2),        \
                        typename(TYPEID(VAR1)), typename(TYPEID(VAR2)),        \
                        typebits(TYPEID(VAR1)), typebits(TYPEID(VAR2)),        \
                        ASSERT_FP_KIND_EXPR(VAR1), ASSERT_FP_KIND_EXPR(VAR2),  \
                        (double)(VAR1), (double)(VAR2)));                      \
} while (0)

#define ASSERT_DOUBLE_CLOSE_TOL(MODE, VAR1, VAR2, TOL) do {                    \
    ASSERT_DOUBLE_CLOSE_TYPES(VAR1, VAR2);                                     \
    ASSERT_TRAP_IF_FALSE(                                                      \
        a_double_##MODE(__FILE__, __LINE__, FUNC__, #VAR1, QUOTE(VAR2),        \
                        typename(TYPEID(VAR1)), typename(TYPEID(VAR2)),        \
                        typebits(TYPEID(VAR1)), typebits(TYPEID(VAR2)),        \
                        (double)(VAR1), (double)(VAR2), (double)(TOL)));       \
} while (0)

#if CC_GCC || CC_CLANG
  #define ASSERT_CLOSE_2(VAR1, VAR2)                                           \
    ASSERT_DOUBLE_CLOSE_ULPS_DIAGNOSTIC(close, VAR1, VAR2)

  #define ASSERT_CLOSE_3(VAR1, VAR2, TOL)                                      \
    ASSERT_DOUBLE_CLOSE_TOL_DIAGNOSTIC(close_tol, VAR1, VAR2, TOL)

  #define ASSERT_NOT_CLOSE_2(VAR1, VAR2)                                       \
    ASSERT_DOUBLE_CLOSE_ULPS_DIAGNOSTIC(not_close, VAR1, VAR2)

  #define ASSERT_NOT_CLOSE_3(VAR1, VAR2, TOL)                                  \
    ASSERT_DOUBLE_CLOSE_TOL_DIAGNOSTIC(not_close_tol, VAR1, VAR2, TOL)
#else
  #define ASSERT_CLOSE_2(VAR1, VAR2)                                           \
      ASSERT_DOUBLE_CLOSE_ULPS(close, VAR1, VAR2)

  #define ASSERT_CLOSE_3(VAR1, VAR2, TOL)                                      \
      ASSERT_DOUBLE_CLOSE_TOL(close_tol, VAR1, VAR2, TOL)

  #define ASSERT_NOT_CLOSE_2(VAR1, VAR2)                                       \
      ASSERT_DOUBLE_CLOSE_ULPS(not_close, VAR1, VAR2)

  #define ASSERT_NOT_CLOSE_3(VAR1, VAR2, TOL)                                  \
      ASSERT_DOUBLE_CLOSE_TOL(not_close_tol, VAR1, VAR2, TOL)
#endif

#define ASSERT_CLOSE(...)     SELECT_ON_NUM_ARGS(ASSERT_CLOSE_, __VA_ARGS__)
#define ASSERT_NOT_CLOSE(...) SELECT_ON_NUM_ARGS(ASSERT_NOT_CLOSE_, __VA_ARGS__)

#endif /* ASSERTIONS_H */

// SPDX-License-Identifier: AGPL
// Copyright (c) 2026 Lucas Mior

#define CBASE_INCLUDE_ONLY 1

#include "base_macros.h"

#if CC_CLANG
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc23-extensions"
#pragma clang diagnostic ignored "-Wunknown-warning-option"
#pragma clang diagnostic ignored "-Wfixed-enum-extension"
#if CBASE_CRT_MSVC
#pragma clang diagnostic ignored "-Wmicrosoft-fixed-enum"
#endif
#endif

#if !defined(TESTING_xenums)
#if defined(__INCLUDE_LEVEL__) && (__INCLUDE_LEVEL__ == 0)
#define TESTING_xenums 1
#else
#define TESTING_xenums 0
#endif
#endif

#if !defined(CBASE_H)
  #if defined(ENUM_NAME) || defined(ENUM_PREFIX_)                              \
      || defined(ENUM_FIELDS) || defined(ENUM_BITFLAGS)                        \
      || defined(EnumUnderlyingType) || defined(ENUM_CHAR_REPR)              \
      || defined(ENUM_PARSE_STRICT) || defined(ENUM_ERROR_BASE)
    #error "include cbase.h before configuring xenums.c"
  #endif
#include "cbase.h"
#endif

#if !defined(EnumUnderlyingType)
  #define EnumUnderlyingType uint32
#endif

#if !defined(ENUM_CHAR_REPR)
  #define ENUM_CHAR_REPR 0
#endif

#if CC_CLANG
  #define EnumUnderlyingType_SPEC : EnumUnderlyingType
#else
  #define EnumUnderlyingType_SPEC
#endif

#if TESTING_xenums && !defined(ENUM_NAME)
#define ENUM_NAME TestFlags
#define ENUM_PREFIX_ TEST_FLAGS_
#define ENUM_BITFLAGS 1
#define ENUM_FIELDS                                                            \
    XX(TEST_FLAGS_READ)                                                        \
    XX(TEST_FLAGS_WRITE)                                                       \
    XX(TEST_FLAGS_EXEC)                                                        \
    XX(TEST_FLAGS_READ_WRITE, TEST_FLAGS_READ|TEST_FLAGS_WRITE)
#endif

#if !defined(__INCLUDE_LEVEL__) || (__INCLUDE_LEVEL__ >= 1)                    \
    || (TESTING_xenums == 0)
  #if !defined(ENUM_NAME)
    #error "ENUM_NAME is not defined"
  #endif
  #if !defined(ENUM_PREFIX_)
    #error "ENUM_PREFIX_ is not defined"
  #endif
  #if !defined(ENUM_FIELDS)
    #error "ENUM_FIELDS is not defined"
  #endif
  #if !defined(ENUM_BITFLAGS)
    #error "ENUM_BITFLAGS is not defined"
  #endif
#endif

#if !defined(XENUMS_DECLARE_ONLY)
#define XENUMS_DECLARE_ONLY 0
#endif

#if !defined(XENUMS_FUNCTIONS_ONLY)
#define XENUMS_FUNCTIONS_ONLY 0
#endif

#if XENUMS_DECLARE_ONLY || XENUMS_FUNCTIONS_ONLY
#define XENUMS_LINKAGE
#else
#define XENUMS_LINKAGE static inline
#endif

#if XENUMS_FUNCTIONS_ONLY == 0

#if ENUM_BITFLAGS
enum CAT(ENUM_NAME, _BitIndices) EnumUnderlyingType_SPEC {
    #define XX_1(e) CAT(e, _BIT_INDEX),
  #if ENUM_CHAR_REPR
    #define XX_2(e, v) CAT(e, _BIT_INDEX),
  #else
    #define XX_2(e, v)
  #endif
    #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

    ENUM_FIELDS

    #undef XX
    #undef XX_1
    #undef XX_2
    CAT(ENUM_PREFIX_, BIT_COUNT)
};
_Static_assert(CAT(ENUM_PREFIX_, BIT_COUNT)
               <= (SIZEOF(EnumUnderlyingType)*CHAR_BIT),
               "bit flag enum does not fit in the underlying integer");
#endif

_Static_assert((EnumUnderlyingType)-1 > 0,
               "enum underlying type must be unsigned");

#if ENUM_BITFLAGS && CC_CLANG
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wduplicate-enum"
#endif

#if ENUM_BITFLAGS == 0
enum CAT(ENUM_NAME, _XenumIndices) {
    #define XX_1(e)        CAT(e, _XENUM_INDEX),
    #define XX_2(e, alias) CAT(e, _XENUM_INDEX),
    #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

    ENUM_FIELDS

    #undef XX
    #undef XX_1
    #undef XX_2
};
#endif

// For bit flag enums, the optional second X macro parameter is a value unless
// ENUM_CHAR_REPR is 1. Only use compositions of previous enum values there, not
// numeric values.
// For non-bit flag enums, the optional second X macro parameter is a string
// literal parse alias. Custom numeric values are not supported for these enums.
// If ENUM_CHAR_REPR is 1, enum aliases are char literals instead.
//
// Passing multiple ENUM names for the same value will break compilation.
enum ENUM_NAME EnumUnderlyingType_SPEC {
#if ENUM_BITFLAGS
    CAT(ENUM_PREFIX_, NONE) = 0,
#endif

#if ENUM_BITFLAGS == 0
    #define XX_1(e)        e = CAT(e, _XENUM_INDEX) + 1,
    #define XX_2(e, alias) e = CAT(e, _XENUM_INDEX) + 1,
#elif ENUM_CHAR_REPR
    #define XX_1(e)        e = (EnumUnderlyingType)1 << CAT(e, _BIT_INDEX),
    #define XX_2(e, alias) e = (EnumUnderlyingType)1 << CAT(e, _BIT_INDEX),
#else
    #define XX_1(e)        e = (EnumUnderlyingType)1 << CAT(e, _BIT_INDEX),
    #define XX_2(e, v)     e = v,
#endif
    #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

    ENUM_FIELDS

    #undef XX
    #undef XX_1
    #undef XX_2

#if ENUM_BITFLAGS
    CAT(ENUM_PREFIX_, LAST)
#else
    CAT(ENUM_PREFIX_, COUNT)
#endif
};
typedef enum ENUM_NAME ENUM_PREFIX_;

// Define ENUM_ERROR_BASE to generate a negative error code constant named
// <enumerator>_CODE for each enumerator, equal to -(ENUM_ERROR_BASE + value).
#if defined(ENUM_ERROR_BASE)
#if ENUM_BITFLAGS
  #error "ENUM_ERROR_BASE does not support bit flag enums"
#endif
enum CAT(ENUM_NAME, _ErrorCodes) {
    #define XX_1(e)        CAT(e, _CODE) = -(ENUM_ERROR_BASE + (int32)e),
    #define XX_2(e, alias) CAT(e, _CODE) = -(ENUM_ERROR_BASE + (int32)e),
    #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

    ENUM_FIELDS

    #undef XX
    #undef XX_1
    #undef XX_2
};
#endif

#endif

#if ENUM_BITFLAGS
XENUMS_LINKAGE void CAT(ENUM_PREFIX_, alias_free)(char *);
XENUMS_LINKAGE void CAT(ENUM_PREFIX_, str_free)(char *);
#endif

XENUMS_LINKAGE int32 CAT(ENUM_PREFIX_, str_len)(enum ENUM_NAME, char **);
XENUMS_LINKAGE char *CAT(ENUM_PREFIX_, str)(enum ENUM_NAME);
XENUMS_LINKAGE int32 CAT(ENUM_PREFIX_, alias_len)(enum ENUM_NAME, char **);
XENUMS_LINKAGE char *CAT(ENUM_PREFIX_, alias)(enum ENUM_NAME);
XENUMS_LINKAGE enum ENUM_NAME CAT(ENUM_PREFIX_, parse)(char *, int32);

#if ENUM_CHAR_REPR && ENUM_BITFLAGS
XENUMS_LINKAGE enum ENUM_NAME CAT(ENUM_PREFIX_, parse_chars)(char **);
#endif

#if XENUMS_DECLARE_ONLY == 0
#if ENUM_BITFLAGS
XENUMS_LINKAGE void
CAT(ENUM_PREFIX_, str_free)(char *str) {
    (void)str;
#if ENUM_BITFLAGS
    free2(str, opt_strlen32(str) + 1);
#endif
    return;
}

XENUMS_LINKAGE void
CAT(ENUM_PREFIX_, alias_free)(char *str) {
    CAT(ENUM_PREFIX_, str_free)(str);
    return;
}
#endif

XENUMS_LINKAGE int32
CAT(ENUM_PREFIX_, str_len)(enum ENUM_NAME val, char **out) {
#if ENUM_BITFLAGS == 0
    switch (val) {
    #define XX_1(e)    case e:                                             \
                           *out = #e;                                      \
                           return STRLIT_LEN(#e);
    #define XX_2(e, v) case e:                                             \
                           *out = #e;                                      \
                           return STRLIT_LEN(#e);
    #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

    ENUM_FIELDS

    #undef XX
    #undef XX_1
    #undef XX_2

    case CAT(ENUM_PREFIX_, COUNT):
        *out = QUOTE(ENUM_PREFIX_) "COUNT";
        return STRLIT_LEN(QUOTE(ENUM_PREFIX_) "COUNT");
    default:
        *out = "Invalid enum value";
        return strlen32(*out);
    }
#else
    char *buffer = NULL;
    int32 buffer_len = 0;
    int32 buffer_cap = 0;
    bool32 is_first = true;

    if (val == 0) {
        char *none = "NONE";
        int32 none_len = strlen32(none);

        *out = xstrndup(none, none_len);
        return none_len;
    }

    #define XX_EXACT(e)                                                        \
        if (val == e) {                                                        \
            *out = xstrndup(#e, STRLIT_LEN(#e));                               \
            return STRLIT_LEN(#e);                                             \
        }
    #define XX_1(e)    XX_EXACT(e)
    #define XX_2(e, v) XX_EXACT(e)
    #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

    ENUM_FIELDS

    #undef XX
    #undef XX_1
    #undef XX_2
    #undef XX_EXACT

    #define XX_BITCHECK(e)                                                     \
        if (val && ((val & e) == e)) {                                         \
            char *name = #e;                                                   \
            int32 len = STRLIT_LEN(#e);                                        \
            int32 new_cap = buffer_len + len + 1;                              \
                                                                               \
            if (!is_first) {                                                   \
                new_cap += 1;                                                  \
            }                                                                  \
                                                                               \
            buffer = realloc2(buffer, buffer_cap, new_cap, SIZEOF(*buffer));   \
            buffer_cap = new_cap;                                              \
            if (!is_first) {                                                   \
                buffer[buffer_len] = '|';                                      \
                buffer_len += 1;                                               \
            }                                                                  \
            memcpy64(buffer + buffer_len, name, len);                          \
            buffer_len += len;                                                 \
                                                                               \
            is_first = false;                                                  \
            val &= (EnumUnderlyingType)~e;                                     \
        }

    #define XX_1(e)    XX_BITCHECK(e)
    #define XX_2(e, v) XX_BITCHECK(e)
    #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

    ENUM_FIELDS

    #undef XX
    #undef XX_1
    #undef XX_2
    #undef XX_BITCHECK

    if (val) {
        error2("Error: bit flags enum contains invalid bit set.\n");
        TRAP();
    }

    buffer[buffer_len] = '\0';
    *out = buffer;
    return buffer_len;
#endif
}

XENUMS_LINKAGE char *
CAT(ENUM_PREFIX_, str)(enum ENUM_NAME val) {
    char *str;

    CAT(ENUM_PREFIX_, str_len)(val, &str);
    return str;
}

XENUMS_LINKAGE int32
CAT(ENUM_PREFIX_, alias_len)(enum ENUM_NAME val, char **out) {
#if ENUM_BITFLAGS == 0
#if ENUM_CHAR_REPR
    #define XX_1(e)
    #define XX_2(e, alias) static char CAT(e, _alias)[] = {alias, '\0'};
    #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

    ENUM_FIELDS

    #undef XX
    #undef XX_1
    #undef XX_2
#endif

    switch (val) {
#if ENUM_CHAR_REPR
    #define XX_1(e)        case e:                                         \
                               *out = #e;                                  \
                               return STRLIT_LEN(#e);
    #define XX_2(e, alias) case e:                                         \
                               *out = CAT(e, _alias);                      \
                               return 1;
#else
    #define XX_1(e)        case e:                                         \
                               *out = #e;                                  \
                               return STRLIT_LEN(#e);
    #define XX_2(e, alias) case e:                                         \
                               *out = alias;                               \
                               return STRLIT_LEN(alias);
#endif
    #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

    ENUM_FIELDS

    #undef XX
    #undef XX_1
    #undef XX_2

    case CAT(ENUM_PREFIX_, COUNT):
        *out = QUOTE(ENUM_PREFIX_) "COUNT";
        return STRLIT_LEN(QUOTE(ENUM_PREFIX_) "COUNT");
    default:
        *out = "Invalid enum value";
        return strlen32(*out);
    }
#elif ENUM_CHAR_REPR
    char *buffer = NULL;
    int32 buffer_len = 0;
    int32 buffer_cap = 0;

    if (val == 0) {
        *out = xstrndup(SL(""));
        return 0;
    }

    #define XX_BITCHECK(e, alias)                                              \
        if (val && ((val & e) == e)) {                                         \
            buffer = realloc2(buffer, buffer_cap, buffer_len + 2,              \
                              SIZEOF(*buffer));                                \
            buffer_cap = buffer_len + 2;                                       \
            buffer[buffer_len] = alias;                                        \
            buffer_len += 1;                                                   \
            val &= (EnumUnderlyingType)~e;                                     \
        }
    #define XX_1(e)
    #define XX_2(e, alias) XX_BITCHECK(e, alias)
    #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

    ENUM_FIELDS

    #undef XX
    #undef XX_1
    #undef XX_2
    #undef XX_BITCHECK

    if (val) {
        error2("Error: bit flags enum contains invalid bit set.\n");
        TRAP();
    }

    buffer[buffer_len] = '\0';
    *out = buffer;
    return buffer_len;
#else
    return CAT(ENUM_PREFIX_, str_len)(val, out);
#endif
}

XENUMS_LINKAGE char *
CAT(ENUM_PREFIX_, alias)(enum ENUM_NAME val) {
    char *str;

    CAT(ENUM_PREFIX_, alias_len)(val, &str);
    return str;
}

#if XENUMS_DECLARE_ONLY == 0
#if (ENUM_CHAR_REPR == 0) && (!defined(ENUM_PARSE_STRICT) || ENUM_BITFLAGS)
static inline bool32
CAT(ENUM_PREFIX_, parse_name_equals)(char *string, int32 string_len,
                                     char *name, int32 name_len) {
    if (string_len != name_len) {
        return 0;
    }

    for (int32 i = 0; i < string_len; i += 1) {
        char left = string[i];
        char right = name[i];

        if ((left == ' ') || (left == '-')) {
            left = '_';
        }
        if ((right == ' ') || (right == '-')) {
            right = '_';
        }
        if ((left >= 'A') && (left <= 'Z')) {
            left = (char)(left - 'A' + 'a');
        }
        if ((right >= 'A') && (right <= 'Z')) {
            right = (char)(right - 'A' + 'a');
        }
        if (left != right) {
            return 0;
        }
    }

    return 1;
}
#endif
#endif

#if (ENUM_CHAR_REPR == 0) && (!defined(ENUM_PARSE_STRICT) || ENUM_BITFLAGS)
#define XENUM_TOKEN_EQUALS_N(token, token_len, name, name_len)             \
    CAT(ENUM_PREFIX_, parse_name_equals)(token, token_len, name, name_len)

#define XENUM_TOKEN_EQUALS(token, token_len, name)                         \
    XENUM_TOKEN_EQUALS_N(token, token_len, name, STRLIT_LEN(name))

#define XENUM_TOKEN_EQUALS_ENUM_NAME(token, token_len, name)               \
    (XENUM_TOKEN_EQUALS(token, token_len, name)                            \
     || (BEGINS_WITH_4(name, STRLIT_LEN(name), QUOTE(ENUM_PREFIX_),        \
                       STRLIT_LEN(QUOTE(ENUM_PREFIX_)))                    \
         && XENUM_TOKEN_EQUALS_N(token, token_len,                         \
                                 &(name)[STRLIT_LEN(QUOTE(ENUM_PREFIX_))], \
                                 STRLIT_LEN(name)                          \
                                 - STRLIT_LEN(QUOTE(ENUM_PREFIX_)))))
#endif

#define XENUM_INVALID_PARSE_RESULT ((enum ENUM_NAME)0)

#if ENUM_CHAR_REPR
#if ENUM_BITFLAGS
XENUMS_LINKAGE enum ENUM_NAME
CAT(ENUM_PREFIX_, parse_chars)(char **cursor) {
    EnumUnderlyingType result = 0;

    if ((cursor == NULL) || (*cursor == NULL)) {
        return XENUM_INVALID_PARSE_RESULT;
    }

    while (true) {
        switch (**cursor) {
            #define XX_1(e)
            #define XX_2(e, alias) case alias:                            \
                                       result |= (EnumUnderlyingType)e;   \
                                       break;
            #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

            ENUM_FIELDS

            #undef XX
            #undef XX_1
            #undef XX_2
        default:
            return (enum ENUM_NAME)result;
        }

        *cursor += 1;
    }
}

static inline enum ENUM_NAME
CAT(ENUM_PREFIX_, parse_loose)(char *string, int32 string_len) {
    EnumUnderlyingType result = 0;
    char *end;

    if ((string == NULL) || (string_len <= 0)) {
        return XENUM_INVALID_PARSE_RESULT;
    }

    end = string + string_len;
    for (char *p = string; p < end; p += 1) {
        switch (*p) {
            #define XX_1(e)
            #define XX_2(e, alias) case alias:                           \
                                       result |= (EnumUnderlyingType)e;  \
                                       break;
            #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

            ENUM_FIELDS

            #undef XX
            #undef XX_1
            #undef XX_2
        default:
            return XENUM_INVALID_PARSE_RESULT;
        }
    }

    return (enum ENUM_NAME)result;
}
#endif

XENUMS_LINKAGE enum ENUM_NAME
CAT(ENUM_PREFIX_, parse)(char *string, int32 string_len) {
#if ENUM_BITFLAGS
  #if defined(ENUM_PARSE_STRICT)
    enum ENUM_NAME result;
    char *alias;
    int32 alias_len;
    bool32 matched;

    if ((string == NULL) || (string_len < 0)) {
        return XENUM_INVALID_PARSE_RESULT;
    }

    result = CAT(ENUM_PREFIX_, parse_loose)(string, string_len);
    alias_len = CAT(ENUM_PREFIX_, alias_len)(result, &alias);
    matched = STREQUAL(string, string_len, alias, alias_len);
    CAT(ENUM_PREFIX_, alias_free)(alias);
    if (!matched) {
        return XENUM_INVALID_PARSE_RESULT;
    }
    return result;
  #else
    return CAT(ENUM_PREFIX_, parse_loose)(string, string_len);
  #endif
#else
    if ((string == NULL) || (string_len != 1)) {
        return XENUM_INVALID_PARSE_RESULT;
    }

    switch (string[0]) {
        #define XX_1(e)
        #define XX_2(e, alias) case alias: return e;
        #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

        ENUM_FIELDS

        #undef XX
        #undef XX_1
        #undef XX_2
    default:
        return XENUM_INVALID_PARSE_RESULT;
    }
#endif
}
#else
#if !defined(ENUM_PARSE_STRICT) || ENUM_BITFLAGS
static inline enum ENUM_NAME
CAT(ENUM_PREFIX_, parse_loose)(char *string, int32 string_len) {
    EnumUnderlyingType result = 0;
    char *p = string;
    char *end;
    bool matched_any = false;

    if (p == NULL || string_len <= 0) {
        return XENUM_INVALID_PARSE_RESULT;
    }

    end = string + string_len;
    while (p < end) {
        char *token;
        int32 token_len;
        int32 matched = 0;

        while (p < end
               && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r'
                   || *p == '|' || *p == '(' || *p == ')')) {
            p += 1;
        }
        if (p >= end) {
            break;
        }

        token = p;
        while (p < end && *p != '|' && *p != '(' && *p != ')') {
            p += 1;
        }
        while ((p > token)
               && (p[-1] == ' ' || p[-1] == '\t' || p[-1] == '\n'
                   || p[-1] == '\r')) {
            p -= 1;
        }
        token_len = (int32)(p - token);
        if (token_len <= 0) {
            return XENUM_INVALID_PARSE_RESULT;
        }

#if ENUM_BITFLAGS
        if (XENUM_TOKEN_EQUALS(token, token_len, QUOTE(ENUM_PREFIX_) "NONE")
            || XENUM_TOKEN_EQUALS(token, token_len, "NONE")) {
            matched = 1;
        }
#endif

#if ENUM_BITFLAGS
        #define XENUM_PARSE_ONE(e)                                        \
            if (!matched                                                  \
                && XENUM_TOKEN_EQUALS_ENUM_NAME(token, token_len, #e)) {  \
                result |= (EnumUnderlyingType)e;                          \
                matched = 1;                                              \
            }
        #define XX_1(e)    XENUM_PARSE_ONE(e)
        #define XX_2(e, v) XENUM_PARSE_ONE(e)
#else
        #define XENUM_PARSE_ONE(e)                                        \
            if (!matched                                                  \
                && XENUM_TOKEN_EQUALS_ENUM_NAME(token, token_len, #e)) {  \
                result = (EnumUnderlyingType)e;                           \
                matched = 1;                                              \
            }
        #define XENUM_PARSE_ALIAS(e, alias)                               \
            XENUM_PARSE_ONE(e)                                            \
            if (!matched                                                  \
                && XENUM_TOKEN_EQUALS(token, token_len, alias)) {         \
                result = (EnumUnderlyingType)e;                           \
                matched = 1;                                              \
            }
        #define XX_1(e)        XENUM_PARSE_ONE(e)
        #define XX_2(e, alias) XENUM_PARSE_ALIAS(e, alias)
#endif
        #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

        ENUM_FIELDS

        #undef XX
        #undef XX_1
        #undef XX_2
#if ENUM_BITFLAGS == 0
        #undef XENUM_PARSE_ALIAS
#endif
        #undef XENUM_PARSE_ONE

        if (!matched) {
            return XENUM_INVALID_PARSE_RESULT;
        }

        matched_any = true;
    }

    if (!matched_any) {
        return XENUM_INVALID_PARSE_RESULT;
    }

    return (enum ENUM_NAME)result;
}
#endif

XENUMS_LINKAGE enum ENUM_NAME
CAT(ENUM_PREFIX_, parse)(char *string, int32 string_len) {
#if defined(ENUM_PARSE_STRICT)
  #if ENUM_BITFLAGS
    enum ENUM_NAME result;
    char *alias;
    int32 alias_len;
    bool32 matched;

    if ((string == NULL) || (string_len < 0)) {
        return XENUM_INVALID_PARSE_RESULT;
    }

    result = CAT(ENUM_PREFIX_, parse_loose)(string, string_len);
    alias_len = CAT(ENUM_PREFIX_, alias_len)(result, &alias);
    matched = STREQUAL(string, string_len, alias, alias_len);
    CAT(ENUM_PREFIX_, alias_free)(alias);
    if (!matched) {
        return XENUM_INVALID_PARSE_RESULT;
    }
    return result;
  #else
    if ((string == NULL) || (string_len < 0)) {
        return XENUM_INVALID_PARSE_RESULT;
    }

    #define XX_1(e)                                                     \
        if (strequal2(string, string_len, #e, STRLIT_LEN(#e))) {        \
            return e;                                                   \
        }
    #define XX_2(e, alias)                                              \
        if (strequal2(string, string_len, alias, STRLIT_LEN(alias))) {  \
            return e;                                                   \
        }
    #define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

    ENUM_FIELDS

    #undef XX
    #undef XX_1
    #undef XX_2

    return XENUM_INVALID_PARSE_RESULT;
  #endif
#else
    return CAT(ENUM_PREFIX_, parse_loose)(string, string_len);
#endif
}
#endif

#if (ENUM_CHAR_REPR == 0) && (!defined(ENUM_PARSE_STRICT) || ENUM_BITFLAGS)
#undef XENUM_TOKEN_EQUALS
#undef XENUM_TOKEN_EQUALS_N
#undef XENUM_TOKEN_EQUALS_ENUM_NAME
#endif
#undef XENUM_INVALID_PARSE_RESULT

#if 0 == TESTING_xenums
static inline void
CAT(ENUM_PREFIX_, functions_sink)(void) {
    (void)CAT(ENUM_PREFIX_, functions_sink);
    (void)CAT(ENUM_PREFIX_, str);
    (void)CAT(ENUM_PREFIX_, alias);
#if ENUM_BITFLAGS
    (void)CAT(ENUM_PREFIX_, str_free);
    (void)CAT(ENUM_PREFIX_, alias_free);
#endif
    (void)CAT(ENUM_PREFIX_, parse);
#if ENUM_CHAR_REPR && ENUM_BITFLAGS
    (void)CAT(ENUM_PREFIX_, parse_chars);
#endif
    return;
}
#endif
#endif

#if !XENUMS_FUNCTIONS_ONLY
#if ENUM_BITFLAGS
static inline void
CAT(ENUM_PREFIX_, flag_failure)(char *file, int32 line, char *func,
                                char *expr, ullong value, char *flag) {
    #define XX(e, ...) | (ullong)e
    ullong known = 0 ENUM_FIELDS;
    #undef XX
    char *names = NULL;

    if (!(value & ~known)) {
        names = CAT(ENUM_PREFIX_, str)((enum ENUM_NAME)value);
    }
    assert_error(file, line, func,
                 "%s = %s (%#llx), expected %s\n",
                 expr, names ? names : "Invalid flag bits", value, flag);
    if (names) {
        CAT(ENUM_PREFIX_, str_free)(names);
    }
    return;
}

#define XX_1(e)                                                               \
    static inline ullong UNUSED                                               \
    CAT(e, _flag_failure)(char *file, int32 line, char *func,                 \
                          char *expr, ullong value, char *flag) {             \
        CAT(ENUM_PREFIX_, flag_failure)(file, line, func, expr, value, flag); \
        return (ullong)e;                                                     \
    }
#else
static inline void
CAT(ENUM_PREFIX_, assert_failure)(char *file, int32 line, char *func,
                                  char *expr, enum AssertCompareMode mode,
                                  AssertCompareValue actual,
                                  enum ENUM_NAME expected) {
    ullong value = actual.kind == ASSERT_COMPARE_VALUE_UNSIGNED
                   ? actual.unsigned_integer
                   : (ullong)actual.integer;
    char *actual_name = "Invalid enum value";
    char *expected_name = CAT(ENUM_PREFIX_, str)(expected);
    char *op = mode == ASSERT_COMPARE_MODE_EQUAL ? "==" : "!=";

    if (value <= (ullong)CAT(ENUM_PREFIX_, COUNT)) {
        actual_name = CAT(ENUM_PREFIX_, str)((enum ENUM_NAME)value);
    }
    if (actual.kind == ASSERT_COMPARE_VALUE_UNSIGNED) {
        assert_error(file, line, func,
                     "%s = %s (%llu) %s %s (%llu)\n",
                     expr, actual_name, value, op, expected_name,
                     (ullong)expected);
    } else {
        assert_error(file, line, func,
                     "%s = %s (%lld) %s %s (%llu)\n",
                     expr, actual_name, actual.integer, op, expected_name,
                     (ullong)expected);
    }
    return;
}

#define XX_1(e)                                                               \
    static inline void UNUSED                                                 \
    CAT(e, _assert_failure)(char *file, int32 line, char *func,               \
                            char *expr, enum AssertCompareMode mode,          \
                            AssertCompareValue actual) {                      \
        CAT(ENUM_PREFIX_, assert_failure)(file, line, func, expr, mode,       \
                                          actual, e);                         \
        return;                                                               \
    }

#endif
#define XX_2(e, alias) XX_1(e)
#define XX(...) SELECT_ON_NUM_ARGS(XX_, __VA_ARGS__)

ENUM_FIELDS
#if ENUM_BITFLAGS
XX_1(CAT(ENUM_PREFIX_, NONE))
#else
XX_1(CAT(ENUM_PREFIX_, COUNT))
#endif

#undef XX
#undef XX_1
#undef XX_2
#endif

#undef XENUMS_LINKAGE
#undef XENUMS_DECLARE_ONLY
#undef XENUMS_FUNCTIONS_ONLY

#undef ENUM_NAME
#undef ENUM_PREFIX_
#undef ENUM_FIELDS
#undef ENUM_BITFLAGS
#undef ENUM_CHAR_REPR
#undef ENUM_PARSE_STRICT
#undef ENUM_ERROR_BASE
#undef EnumUnderlyingType
#undef EnumUnderlyingType_SPEC

#if TESTING_xenums                                \
    && !defined(TESTING_xenums_started)           \
    && !defined(XENUMS_NO_TESTS)
#define TESTING_xenums_started

#define ENUM_NAME TestNormal
#define ENUM_PREFIX_ TEST_NORMAL_
#define ENUM_BITFLAGS 0
#define ENUM_ERROR_BASE 9000
#define ENUM_FIELDS                                 \
    XX(TEST_NORMAL_APPLE)                           \
    XX(TEST_NORMAL_BANANA, "banana")                \
    XX(TEST_NORMAL_CHERRY, "cherry")                \
    XX(TEST_NORMAL_PEANUT_BUTTER, "peanut butter")
#include "xenums.c"

#define ENUM_NAME TestStrictNormal
#define ENUM_PREFIX_ TEST_STRICT_NORMAL_
#define ENUM_BITFLAGS 0
#define ENUM_PARSE_STRICT
#define ENUM_FIELDS                                        \
    XX(TEST_STRICT_NORMAL_APPLE)                           \
    XX(TEST_STRICT_NORMAL_BANANA, "banana")                \
    XX(TEST_STRICT_NORMAL_PEANUT_BUTTER, "peanut butter")  \
    XX(TEST_STRICT_NORMAL_DOUBLE_SPACE, "two  spaces")
#include "xenums.c"

#define ENUM_NAME TestStrictFlags
#define ENUM_PREFIX_ TEST_STRICT_FLAGS_
#define ENUM_BITFLAGS 1
#define ENUM_PARSE_STRICT
#define ENUM_FIELDS                         \
    XX(TEST_STRICT_FLAGS_READ)              \
    XX(TEST_STRICT_FLAGS_WRITE)             \
    XX(TEST_STRICT_FLAGS_EXEC)
#include "xenums.c"

#define ENUM_NAME TestCharRepr
#define ENUM_PREFIX_ TEST_CHAR_REPR_
#define ENUM_BITFLAGS 0
#define ENUM_CHAR_REPR 1
#define ENUM_FIELDS                               \
    XX(TEST_CHAR_REPR_IDENTIFIER)                 \
    XX(TEST_CHAR_REPR_PLUS, '+')                  \
    XX(TEST_CHAR_REPR_MINUS, '-')                 \
    XX(TEST_CHAR_REPR_PIPE, '|')                  \
    XX(TEST_CHAR_REPR_CLOSE_PAREN, ')')
#include "xenums.c"

#define ENUM_NAME TestCharFlags
#define ENUM_PREFIX_ TEST_CHAR_FLAGS_
#define ENUM_BITFLAGS 1
#define ENUM_CHAR_REPR 1
#define ENUM_FIELDS                               \
    XX(TEST_CHAR_FLAGS_READ, 'r')                 \
    XX(TEST_CHAR_FLAGS_WRITE, 'w')                \
    XX(TEST_CHAR_FLAGS_EXEC, 'x')
#include "xenums.c"

#define ENUM_NAME TestStrictCharFlags
#define ENUM_PREFIX_ TEST_STRICT_CHAR_FLAGS_
#define ENUM_BITFLAGS 1
#define ENUM_CHAR_REPR 1
#define ENUM_PARSE_STRICT
#define ENUM_FIELDS                              \
    XX(TEST_STRICT_CHAR_FLAGS_READ, 'r')         \
    XX(TEST_STRICT_CHAR_FLAGS_WRITE, 'w')        \
    XX(TEST_STRICT_CHAR_FLAGS_EXEC, 'x')
#include "xenums.c"

int
main(void) {
    char *s;
    TEST_FLAGS_ flags = TEST_FLAGS_READ;
    TEST_NORMAL_ normal = TEST_NORMAL_APPLE;
    char *cursor;

    ASSERT_EQ(TEST_FLAGS_READ_BIT_INDEX, 0);
    ASSERT(3 == TEST_FLAGS_BIT_COUNT);
    ASSERT(TEST_FLAGS_READ == (1 << 0));
    ASSERT(TEST_FLAGS_WRITE == (1 << 1));
    ASSERT(TEST_FLAGS_EXEC == (1 << 2));
    ASSERT_FLAG(flags, TEST_FLAGS_READ);
    ASSERT_FLAG(flags | TEST_FLAGS_WRITE, TEST_FLAGS_READ_WRITE);
    ASSERT_FLAG(flags | TEST_FLAGS_EXEC, TEST_FLAGS_READ);
    ASSERT_FLAG(flags | TEST_FLAGS_EXEC, TEST_FLAGS_READ | TEST_FLAGS_EXEC);
    ASSERT(normal == TEST_NORMAL_APPLE);

    s = TEST_FLAGS_str(TEST_FLAGS_READ);
    ASSERT_EQ(s, "TEST_FLAGS_READ");

    TEST_FLAGS_str_free(s);

    s = TEST_FLAGS_alias(TEST_FLAGS_READ);
    ASSERT_EQ(s, "TEST_FLAGS_READ");

    TEST_FLAGS_alias_free(s);

    s = TEST_FLAGS_str(TEST_FLAGS_READ | TEST_FLAGS_EXEC);
    ASSERT_EQ(s, "TEST_FLAGS_READ|TEST_FLAGS_EXEC");

    TEST_FLAGS_str_free(s);

    s = TEST_FLAGS_alias(TEST_FLAGS_READ | TEST_FLAGS_EXEC);
    ASSERT_EQ(s, "TEST_FLAGS_READ|TEST_FLAGS_EXEC");

    TEST_FLAGS_alias_free(s);

    s = TEST_FLAGS_str(TEST_FLAGS_READ_WRITE);
    ASSERT_EQ(s, "TEST_FLAGS_READ_WRITE");

    TEST_FLAGS_str_free(s);

    s = TEST_FLAGS_str(TEST_FLAGS_READ | TEST_FLAGS_WRITE | TEST_FLAGS_EXEC);
    ASSERT_EQ(s, "TEST_FLAGS_READ|TEST_FLAGS_WRITE|TEST_FLAGS_EXEC");

    TEST_FLAGS_str_free(s);

    s = TEST_FLAGS_str(0);
    ASSERT_EQ(s, "NONE");

    TEST_FLAGS_str_free(s);

    ASSERT(TEST_FLAGS_parse(SL("TEST_FLAGS_READ")) == TEST_FLAGS_READ);
    ASSERT(TEST_FLAGS_parse(SL("TEST_FLAGS_READ | TEST_FLAGS_EXEC"))
           == (TEST_FLAGS_READ | TEST_FLAGS_EXEC));
    ASSERT(TEST_FLAGS_parse(SL("READ|WRITE"))
            == (TEST_FLAGS_READ | TEST_FLAGS_WRITE));
    ASSERT(TEST_FLAGS_parse(SL("READ_WRITE")) == TEST_FLAGS_READ_WRITE);
    ASSERT(TEST_FLAGS_parse(SL("NONE")) == TEST_FLAGS_NONE);
    ASSERT(TEST_FLAGS_parse(SL("")) == TEST_FLAGS_NONE);
    ASSERT(TEST_FLAGS_parse(SL("   ")) == TEST_FLAGS_NONE);
    ASSERT(TEST_FLAGS_parse(SL("unknown")) == TEST_FLAGS_NONE);
    ASSERT(TEST_FLAGS_parse(SL("READ|unknown")) == TEST_FLAGS_NONE);
    ASSERT(TEST_FLAGS_parse(SL("@")) == TEST_FLAGS_NONE);
    ASSERT(TEST_STRICT_FLAGS_parse(SL("TEST_STRICT_FLAGS_READ"))
           == TEST_STRICT_FLAGS_READ);
    ASSERT(TEST_STRICT_FLAGS_parse(SL("TEST_STRICT_FLAGS_READ|"
                                      "TEST_STRICT_FLAGS_EXEC"))
           == (TEST_STRICT_FLAGS_READ | TEST_STRICT_FLAGS_EXEC));
    ASSERT(TEST_STRICT_FLAGS_parse(SL("READ")) == TEST_STRICT_FLAGS_NONE);
    ASSERT(TEST_STRICT_FLAGS_parse(SL("TEST_STRICT_FLAGS_READ | "
                                      "TEST_STRICT_FLAGS_EXEC"))
           == TEST_STRICT_FLAGS_NONE);

    {
        char counted[] = {'R', 'E', 'A', 'D',};

        ASSERT(TEST_FLAGS_parse(counted, (int32)SIZEOF(counted))
               == TEST_FLAGS_READ);
    }

    ASSERT_EQ(TEST_NORMAL_APPLE, 1);
    ASSERT_EQ(TEST_NORMAL_BANANA, 2);
    ASSERT_EQ(TEST_NORMAL_CHERRY, 3);
    ASSERT_EQ(TEST_NORMAL_COUNT, 5);

    ASSERT_EQ(TEST_NORMAL_APPLE_CODE, -9001);
    ASSERT_EQ(TEST_NORMAL_PEANUT_BUTTER_CODE, -9004);

    s = TEST_NORMAL_str(TEST_NORMAL_APPLE);
    ASSERT_EQ(s, "TEST_NORMAL_APPLE");

    s = TEST_NORMAL_alias(TEST_NORMAL_APPLE);
    ASSERT_EQ(s, "TEST_NORMAL_APPLE");

    s = TEST_NORMAL_str(TEST_NORMAL_BANANA);
    ASSERT_EQ(s, "TEST_NORMAL_BANANA");

    s = TEST_NORMAL_alias(TEST_NORMAL_BANANA);
    ASSERT_EQ(s, "banana");

    s = TEST_NORMAL_str(TEST_NORMAL_CHERRY);
    ASSERT_EQ(s, "TEST_NORMAL_CHERRY");

    s = TEST_NORMAL_alias(TEST_NORMAL_CHERRY);
    ASSERT_EQ(s, "cherry");

    ASSERT_EQ_ENUM(TEST_NORMAL_parse(SL("TEST_NORMAL_APPLE")),
                   TEST_NORMAL_APPLE);
    ASSERT_EQ_ENUM(TEST_NORMAL_parse(SL("BANANA")), TEST_NORMAL_BANANA);
    ASSERT(TEST_NORMAL_parse(SL("banana")) == TEST_NORMAL_BANANA);
    ASSERT(TEST_NORMAL_parse(SL("TEST_NORMAL_CHERRY")) == TEST_NORMAL_CHERRY);
    ASSERT_EQ_ENUM(TEST_NORMAL_parse(SL("cherry")), TEST_NORMAL_CHERRY);
    ASSERT(TEST_NORMAL_parse(SL("peanut_butter")) == TEST_NORMAL_PEANUT_BUTTER);
    ASSERT(TEST_NORMAL_parse(SL("PeAnUt BuTtEr")) == TEST_NORMAL_PEANUT_BUTTER);
    ASSERT(TEST_NORMAL_parse(SL("PEANUT-BUTTER")) == TEST_NORMAL_PEANUT_BUTTER);
    ASSERT(TEST_NORMAL_parse(SL("TEST_NORMAL_COUNT")) == 0);
    ASSERT(TEST_NORMAL_parse(SL("COUNT")) == 0);
    ASSERT(TEST_NORMAL_parse(SL("")) == 0);
    ASSERT(TEST_NORMAL_parse(SL("   ")) == 0);
    ASSERT(TEST_NORMAL_parse(SL("unknown")) == 0);
    ASSERT(TEST_NORMAL_parse(SL("banana unknown")) == 0);
    ASSERT(TEST_NORMAL_parse(SL("@")) == 0);
    ASSERT(TEST_STRICT_NORMAL_parse(SL("TEST_STRICT_NORMAL_APPLE"))
           == TEST_STRICT_NORMAL_APPLE);
    ASSERT(TEST_STRICT_NORMAL_parse(SL("APPLE")) == 0);
    ASSERT(TEST_STRICT_NORMAL_parse(SL("banana"))
           == TEST_STRICT_NORMAL_BANANA);
    ASSERT(TEST_STRICT_NORMAL_parse(SL("BANANA")) == 0);
    ASSERT(TEST_STRICT_NORMAL_parse(SL("TEST_STRICT_NORMAL_BANANA")) == 0);
    ASSERT(TEST_STRICT_NORMAL_parse(SL("PeAnUt BuTtEr")) == 0);
    ASSERT(TEST_STRICT_NORMAL_parse(SL("peanut butter"))
           == TEST_STRICT_NORMAL_PEANUT_BUTTER);
    ASSERT(TEST_STRICT_NORMAL_parse(SL("two  spaces"))
           == TEST_STRICT_NORMAL_DOUBLE_SPACE);
    ASSERT(TEST_STRICT_NORMAL_parse(SL("two spaces")) == 0);
    s = TEST_STRICT_NORMAL_alias(TEST_STRICT_NORMAL_DOUBLE_SPACE);
    ASSERT_EQ(s, "two  spaces");

    {
        char counted[] = {'c', 'h', 'e', 'r', 'r', 'y',};
        char counted_prefix[] = "banana suffix";
        char *prefix = "banana";

        ASSERT(TEST_NORMAL_parse(counted, (int32)SIZEOF(counted))
               == TEST_NORMAL_CHERRY);
        ASSERT(TEST_NORMAL_parse(counted_prefix, strlen32(prefix))
               == TEST_NORMAL_BANANA);
    }

    ASSERT(TEST_STRICT_NORMAL_parse(SL("TEST_STRICT_NORMAL_COUNT")) == 0);

    ASSERT_EQ_ENUM(TEST_NORMAL_COUNT, TEST_NORMAL_COUNT);
    ASSERT_NE_ENUM(TEST_NORMAL_parse(SL("unknown")), TEST_NORMAL_APPLE);
#if OS_UNIX && DEBUGGING
    ASSERT_TRAPS(ASSERT_FLAG(flags, TEST_FLAGS_READ_WRITE));
    ASSERT_TRAPS(ASSERT_FLAG(flags, TEST_FLAGS_READ | TEST_FLAGS_EXEC));
    ASSERT_TRAPS(ASSERT_FLAG(flags, TEST_FLAGS_EXEC | TEST_FLAGS_READ));
    ASSERT_TRAPS(ASSERT_EQ_ENUM(normal, TEST_NORMAL_BANANA));
    ASSERT_TRAPS(ASSERT_NE_ENUM(normal, TEST_NORMAL_APPLE));
#endif

    s = TEST_NORMAL_str(TEST_NORMAL_COUNT);
    ASSERT_EQ(s, "TEST_NORMAL_COUNT");

    s = TEST_NORMAL_alias(TEST_NORMAL_COUNT);
    ASSERT_EQ(s, "TEST_NORMAL_COUNT");

    s = TEST_NORMAL_str(0);
    ASSERT_EQ(s, "Invalid enum value");

    s = TEST_NORMAL_alias(0);
    ASSERT_EQ(s, "Invalid enum value");

    s = TEST_NORMAL_str(999);
    ASSERT_EQ(s, "Invalid enum value");

    ASSERT_EQ(TEST_CHAR_REPR_IDENTIFIER, 1);
    ASSERT_EQ(TEST_CHAR_REPR_PLUS, 2);
    ASSERT_EQ(TEST_CHAR_REPR_COUNT, 6);

    s = TEST_CHAR_REPR_alias(TEST_CHAR_REPR_PLUS);
    ASSERT_EQ(s, "+");

    s = TEST_CHAR_REPR_alias(TEST_CHAR_REPR_IDENTIFIER);
    ASSERT_EQ(s, "TEST_CHAR_REPR_IDENTIFIER");

    ASSERT_EQ_ENUM(TEST_CHAR_REPR_parse(SL("+")), TEST_CHAR_REPR_PLUS);
    ASSERT(TEST_CHAR_REPR_parse(SL("-")) == TEST_CHAR_REPR_MINUS);
    ASSERT(TEST_CHAR_REPR_parse(SL("|")) == TEST_CHAR_REPR_PIPE);
    ASSERT(TEST_CHAR_REPR_parse(SL(")")) == TEST_CHAR_REPR_CLOSE_PAREN);
    ASSERT(TEST_CHAR_REPR_parse(SL("TEST_CHAR_REPR_PLUS")) == 0);
    ASSERT(TEST_CHAR_REPR_parse(SL("")) == 0);
    ASSERT(TEST_CHAR_REPR_parse(SL(" + ")) == 0);

    ASSERT_EQ(TEST_CHAR_FLAGS_READ_BIT_INDEX, 0);
    ASSERT_EQ(TEST_CHAR_FLAGS_BIT_COUNT, 3);
    ASSERT_EQ(TEST_CHAR_FLAGS_READ, 1 << 0);
    ASSERT_EQ(TEST_CHAR_FLAGS_WRITE, 1 << 1);
    ASSERT_EQ(TEST_CHAR_FLAGS_EXEC, 1 << 2);

    s = TEST_CHAR_FLAGS_alias(TEST_CHAR_FLAGS_READ);
    ASSERT_EQ(s, "r");

    TEST_CHAR_FLAGS_alias_free(s);

    s = TEST_CHAR_FLAGS_alias(TEST_CHAR_FLAGS_READ | TEST_CHAR_FLAGS_EXEC);
    ASSERT_EQ(s, "rx");

    TEST_CHAR_FLAGS_alias_free(s);

    s = TEST_CHAR_FLAGS_alias(TEST_CHAR_FLAGS_NONE);
    ASSERT_EQ(s, "");

    TEST_CHAR_FLAGS_alias_free(s);

    ASSERT(TEST_CHAR_FLAGS_parse(SL("r")) == TEST_CHAR_FLAGS_READ);
    ASSERT(TEST_CHAR_FLAGS_parse(SL("rw"))
           == (TEST_CHAR_FLAGS_READ | TEST_CHAR_FLAGS_WRITE));
    ASSERT(TEST_CHAR_FLAGS_parse(SL(""))
           == TEST_CHAR_FLAGS_NONE);
    ASSERT(TEST_CHAR_FLAGS_parse(SL("TEST_CHAR_FLAGS_READ"))
           == TEST_CHAR_FLAGS_NONE);
    ASSERT(TEST_CHAR_FLAGS_parse(SL("r|x"))
           == TEST_CHAR_FLAGS_NONE);
    ASSERT(TEST_CHAR_FLAGS_parse(SL("z"))
           == TEST_CHAR_FLAGS_NONE);
    ASSERT(TEST_STRICT_CHAR_FLAGS_parse(SL("rx"))
           == (TEST_STRICT_CHAR_FLAGS_READ | TEST_STRICT_CHAR_FLAGS_EXEC));
    ASSERT(TEST_STRICT_CHAR_FLAGS_parse(SL("xr"))
           == TEST_STRICT_CHAR_FLAGS_NONE);
    ASSERT(TEST_STRICT_CHAR_FLAGS_parse(SL("r|x"))
           == TEST_STRICT_CHAR_FLAGS_NONE);
    ASSERT(TEST_STRICT_CHAR_FLAGS_parse(SL(""))
           == TEST_STRICT_CHAR_FLAGS_NONE);

    cursor = "rw-width";
    ASSERT(TEST_CHAR_FLAGS_parse_chars(&cursor)
           == (TEST_CHAR_FLAGS_READ | TEST_CHAR_FLAGS_WRITE));
    ASSERT_EQ(cursor, "-width");

    cursor = "z";
    ASSERT(TEST_CHAR_FLAGS_parse_chars(&cursor) == TEST_CHAR_FLAGS_NONE);
    ASSERT_EQ(cursor, "z");

    fmt_printf("xenums.c: All tests passed successfully.\n");
    return EXIT_SUCCESS;
}

#define CBASE_IMPLEMENT
#include "cbase.h"

#endif /* TESTING_xenums && !defined(TESTING_xenums_started)
          && !defined(XENUMS_NO_TESTS) */

#if CC_CLANG
#pragma clang diagnostic pop
#endif

#undef CBASE_INCLUDE_ONLY

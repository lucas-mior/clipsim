// SPDX-License-Identifier: AGPL
// Copyright (c) 2026 Lucas Mior

#if !defined(UTF8_C)
#define UTF8_C

#if !defined(TESTING_utf8)
#if defined(__INCLUDE_LEVEL__) && (__INCLUDE_LEVEL__ == 0)
#define TESTING_utf8 1
#else
#define TESTING_utf8 0
#endif
#endif

#include "cbase.h"

static uint8 utf8_byte[] = {
    0x80,
    0,
    0xC0,
    0xE0,
    0xF0,
};
static uint8 utf8_mask[] = {
    0xC0,
    0x80,
    0xE0,
    0xF0,
    0xF8,
};
static uint32 utf8_min[] = {
    0,
    0,
    0x80,
    0x800,
    0x10000,
};
static uint32 utf8_max[] = {
    0x10FFFF,
    0x7F,
    0x7FF,
    0xFFFF,
    0x10FFFF,
};

uint32
utf8_decode_byte(char c, int32 *index) {
    for (*index = 0; *index < LENGTH(utf8_mask); *index += 1) {
        if (((uint8)c & utf8_mask[*index]) == utf8_byte[*index]) {
            return (uint8)c & ~utf8_mask[*index];
        }
    }

    return 0;
}

char
utf8_encode_byte(uint32 u, int32 idx) {
    return (char)(utf8_byte[idx] | (u & (uint32)~utf8_mask[idx]));
}

int32
utf8_validate(uint32 *u, int32 idx) {
    if (!BETWEEN(*u, utf8_min[idx], utf8_max[idx])
        || BETWEEN(*u, 0xD800, 0xDFFF)) {
        *u = UTF_INVALID;
    }
    for (idx = 1; *u > utf8_max[idx]; idx += 1) {
    }

    return idx;
}

int32
utf8_decode_raw(char *c, uint32 *u, int32 clen) {
    int32 len;
    uint32 rune_decoded;

    *u = UTF_INVALID;
    if (clen <= 0) {
        return 0;
    }

    rune_decoded = (uint8)c[0];
    if (rune_decoded < 0x80) {
        *u = rune_decoded;
        return 1;
    }
    if (rune_decoded < 0xC0) {
        return 1;
    }

    if (rune_decoded < 0xE0) {
        len = 2;
        rune_decoded &= 0x1F;
    } else if (rune_decoded < 0xF0) {
        len = 3;
        rune_decoded &= 0x0F;
    } else if (rune_decoded < 0xF8) {
        len = 4;
        rune_decoded &= 0x07;
    } else {
        return 1;
    }
    for (int32 i = 1; i < len; i += 1) {
        uint32 byte;

        if (i >= clen) {
            return 0;
        }

        byte = (uint8)c[i];
        if ((byte & 0xC0) != 0x80) {
            return i;
        }

        rune_decoded = (rune_decoded << 6) | (byte & 0x3F);
    }
    if (BETWEEN(rune_decoded, utf8_min[len], utf8_max[len])
        && !BETWEEN(rune_decoded, 0xD800, 0xDFFF)) {
        *u = rune_decoded;
    }

    return len;
}

int32
utf8_encode_raw(uint32 u, char *c) {
    int32 len;

    len = utf8_validate(&u, 0);
    if (len > 4) {
        return 0;
    }

    for (int32 i = len - 1; i != 0; i -= 1) {
        c[i] = utf8_encode_byte(u, 0);
        u >>= 6;
    }
    c[0] = utf8_encode_byte(u, len);

    return len;
}

bool
utf8_valid(char *text, int32 text_len, int32 *bad_offset) {
    uint32 rune;

    for (int32 i = 0; i < text_len;) {
        char encoded[4];
        int32 encoded_len;
        int32 step;

        step = utf8_decode_raw(text + i, &rune, text_len - i);
        encoded_len = utf8_encode_raw(rune, encoded);
        if ((step <= 0)
            || (encoded_len != step)
            || (memcmp64(encoded, text + i, step) != 0)) {
            if (bad_offset) {
                *bad_offset = i;
            }
            return false;
        }

        i += step;
    }

    return true;
}

bool
utf8_has_bom(char *text, int32 text_len) {
    if (text_len < 3) {
        return false;
    }
    if ((uint8)text[0] != 0xEF) {
        return false;
    }
    if ((uint8)text[1] != 0xBB) {
        return false;
    }
    if ((uint8)text[2] != 0xBF) {
        return false;
    }

    return true;
}

int32
utf8_decode(char *string, int32 string_len, uint32 *rune) {
    int32 result;
    uint32 decoded;

    result = utf8_decode_raw(string, &decoded, string_len);
    if (result <= 0) {
        result = 1;
        decoded = '.';
    }
    if (rune) {
        *rune = decoded;
    }

    return result;
}

int32
utf8_encode(uint32 rune, char *buffer, int32 buffer_capacity) {
    char encoded[4];
    int32 result;

    result = utf8_encode_raw(rune, encoded);
    if (result > buffer_capacity) {
        return 0;
    }

    if (result > 0) {
        for (int32 i = 0; i < result; i += 1) {
            buffer[i] = encoded[i];
        }
    }

    return result;
}

#if !OS_WINDOWS
int32
utf8_char_width(uint32 rune) {
    int32 width;
    int32 result;

    width = (int32)wcwidth((wchar_t)rune);
    if (width < 0) {
        result = 1;
    } else {
        result = (int32)width;
    }

    return result;
}
#endif

int32
utf8_next_position(char *string, int32 string_len, int32 byte) {
    int32 length;
    int32 result;
    uint32 rune;

    if (byte >= string_len) {
        return string_len;
    }

    length = utf8_decode(string + byte, string_len - byte, &rune);
    result = byte + length;
    if (result > string_len) {
        result = string_len;
    }

    return result;
}

int32
utf8_characters(char *string, int32 string_len) {
    int32 result;
    int32 byte;

    result = 0;
    byte = 0;
    while (byte < string_len) {
        byte = utf8_next_position(string, string_len, byte);
        result += 1;
    }

    return result;
}

int32
utf8_byte_position(char *string, int32 string_len, int32 character) {
    int32 byte;

    if (character <= 0) {
        return 0;
    }

    byte = 0;
    for (int32 i = 0; (i < character) && (byte < string_len); i += 1) {
        byte = utf8_next_position(string, string_len, byte);
    }

    return byte;
}

#if !OS_WINDOWS
int32
utf8_width(char *string, int32 string_len) {
    int32 result;
    int32 byte;

    result = 0;
    byte = 0;
    while (byte < string_len) {
        int32 length;
        uint32 rune;

        length = utf8_decode(string + byte, string_len - byte, &rune);
        result += utf8_char_width(rune);
        byte += length;
    }

    return result;
}
#endif

#if !OS_WINDOWS
int32
utf8_suffix_width_position(char *string, int32 string_len, int32 max_width) {
    int32 byte;
    int32 remaining_width;

    if (max_width <= 0) {
        return string_len;
    }

    byte = 0;
    remaining_width = utf8_width(string, string_len);
    while (byte < string_len) {
        int32 length;
        uint32 rune;

        if (remaining_width <= max_width) {
            return byte;
        }

        length = utf8_decode(string + byte, string_len - byte, &rune);
        remaining_width -= utf8_char_width(rune);
        byte += length;
    }

    return string_len;
}
#endif

#if !OS_WINDOWS
int32
utf8_cut_width(char *string, int32 string_len, int32 max_width) {
    int32 byte;
    int32 result_width;

    byte = 0;
    result_width = 0;
    while (byte < string_len) {
        int32 length;
        int32 next_width;
        uint32 rune;

        length = utf8_decode(string + byte, string_len - byte, &rune);
        next_width = result_width + utf8_char_width(rune);
        if (next_width > max_width) {
            return byte;
        }

        result_width = next_width;
        byte += length;
    }

    return string_len;
}
#endif

int32
utf8_capitalize_first_letters(char *string, int32 string_len,
                              char *buffer, int32 buffer_capacity) {
    int32 byte;
    int32 result_len;
    wchar_t previous;

    byte = 0;
    previous = 0;
    result_len = 0;
    while (byte < string_len) {
        char encoded[4];
        int32 encoded_len;
        int32 length;
        uint32 rune;
        wchar_t wc;

        length = utf8_decode(string + byte, string_len - byte, &rune);
        wc = (wchar_t)rune;
        if (!iswalpha((wint_t)previous) && (previous != L'\'')) {
            wc = (wchar_t)towupper((wint_t)wc);
        }

        encoded_len = utf8_encode((uint32)wc, encoded, SIZEOF(encoded));
        if (encoded_len <= 0) {
            encoded_len = length;
            if ((buffer)
                && ((result_len + encoded_len) <= buffer_capacity)) {
                for (int32 i = 0; i < encoded_len; i += 1) {
                    buffer[result_len + i] = string[byte + i];
                }
            }
        } else if ((buffer)
                   && ((result_len + encoded_len) <= buffer_capacity)) {
            for (int32 i = 0; i < encoded_len; i += 1) {
                buffer[result_len + i] = encoded[i];
            }
        }

        result_len += encoded_len;
        previous = wc;
        byte += length;
    }

    return result_len;
}

static bool
utf8_random_rune_allowed(uint32 u) {
    if (u == UTF_INVALID) {
        return false;
    }
    if (BETWEEN(u, 0xD800, 0xDFFF)) {
        return false;
    }

    return true;
}

int32
utf8_random_string(char *buffer, int32 capacity, int32 min_len) {
    int32 max_len = capacity - 1;
    int32 target_len = min_len;
    int32 range;
    int32 current_byte_len;

    if (capacity <= 0) {
        return 0;
    }

    if (target_len > max_len) {
        target_len = max_len;
    }

    range = max_len - target_len + 1;

    if (range > 1) {
        target_len = target_len + (rand_int() % range);
    }

    current_byte_len = 0;

    while (current_byte_len < target_len) {
        char temp_buf[4];
        int32 choice = rand_int() % 4;
        uint32 u = 0;
        int32 encoded_len;

        if (choice == 0) {
            /* Printable ASCII only: space (0x20) to tilde (0x7E) */
            u = (uint32)(0x20 + (rand_int() % (0x7E - 0x20 + 1)));
        } else if (choice == 1) {
            /* Printable 2-byte: Exclude C1 control codes (0x80-0x9F) */
            u = (uint32)(0xA0 + (rand_int() % (0x7FF - 0xA0 + 1)));
        } else if (choice == 2) {
            u = (uint32)(0x800 + (rand_int() % (0xFFFF - 0x800 + 1)));
        } else {
            u = (uint32)(0x10000
                         + (rand_int() % (0x10FFFF - 0x10000 + 1)));
        }

        if (!utf8_random_rune_allowed(u)) {
            continue;
        }

        encoded_len = utf8_encode(u, temp_buf, SIZEOF(temp_buf));

        if (encoded_len > 0) {
            if (current_byte_len + encoded_len <= max_len) {
                for (int32 i = 0; i < encoded_len; i += 1) {
                    buffer[current_byte_len] = temp_buf[i];
                    current_byte_len += 1;
                }
            } else {
                if (current_byte_len + 1 <= max_len) {
                    int32 ascii_val = 32 + (rand_int() % 95);

                    buffer[current_byte_len] = (char)ascii_val;
                    current_byte_len += 1;
                } else {
                    break;
                }
            }
        }
    }
    buffer[current_byte_len] = '\0';

    return current_byte_len;
}

#if 0 == TESTING_utf8
static inline void
utf8_functions_sink(void) {
    (void)utf8_suffix_width_position;
    (void)utf8_functions_sink;
    (void)utf8_decode;
    (void)utf8_encode;
    (void)utf8_characters;
    (void)utf8_byte_position;
    (void)utf8_next_position;
    (void)utf8_capitalize_first_letters;
    (void)utf8_valid;
    (void)utf8_has_bom;
#if !OS_WINDOWS
    (void)utf8_cut_width;
#endif
    (void)utf8_random_string;
    return;
}
#endif

#if TESTING_utf8
#define CBASE_IMPLEMENT
#include "cbase.h"

int
main(void) {
    {
        char buf[5];
        uint32 u;
        int32 len;

        /* Test 1-byte ASCII */
        len = utf8_encode(0x41, buf, SIZEOF(buf));
        ASSERT_EQ(len, 1);
        ASSERT_EQ(buf[0], 'A');
        len = utf8_decode(buf, 1, &u);
        ASSERT_EQ(len, 1);
        ASSERT_EQ(u, 0x41);

        /* Test 2-byte (e.g. U+00F1 n with tilde) */
        len = utf8_encode(0xF1, buf, SIZEOF(buf));
        ASSERT_EQ(len, 2);
        len = utf8_decode(buf, 2, &u);
        ASSERT_EQ(len, 2);
        ASSERT_EQ(u, 0xF1);

        /* Test 3-byte (e.g. U+20AC Euro sign) */
        len = utf8_encode(0x20AC, buf, SIZEOF(buf));
        ASSERT_EQ(len, 3);
        len = utf8_decode(buf, 3, &u);
        ASSERT_EQ(len, 3);
        ASSERT_EQ(u, 0x20AC);

        /* Test 4-byte (e.g. U+1F60A Smiling Face) */
        len = utf8_encode(0x1F60A, buf, SIZEOF(buf));
        ASSERT_EQ(len, 4);
        len = utf8_decode(buf, 4, &u);
        ASSERT_EQ(len, 4);
        ASSERT_EQ(u, 0x1F60A);
    }

    /* String Traversal Test with Multi-codepoint Emoji */
    {
        /*
         * String contains:
         * 'A'      (U+0041)
         * 'ñ'      (U+00F1)
         * '€'      (U+20AC)
         * '😊'     (U+1F60A)
         * '🇩🇪'     (U+1F1E9 + U+1F1EA)  <-- Fixed 'D'
         */
        char *test_str = "Añ€😊🇩🇪";
        uint32 expected[] = {
            0x41,
            0xF1,
            0x20AC,
            0x1F60A,
            0x1F1E9, // Regional Indicator D
            0x1F1EA, // Regional Indicator E
        };
        int32 str_len = strlen32(test_str);
        int32 consumed_total = 0;
        int32 expected_idx = 0;

        while (consumed_total < str_len) {
            uint32 u;
            int32 len;

            len = utf8_decode(test_str + consumed_total,
                              str_len - consumed_total, &u);

            ASSERT_EQ(u, expected[expected_idx]);

            consumed_total += len;
            expected_idx += 1;
        }

        ASSERT_EQ(expected_idx, 6);
        ASSERT_EQ(consumed_total, str_len);
    }

    {
        uint32 u;
        int32 len;

        /* Valid character */
        u = 0x41;
        len = utf8_validate(&u, 0);
        ASSERT_EQ(len, 1);
        ASSERT_EQ(u, 0x41);

        /* Invalid surrogate half */
        u = 0xD800;
        len = utf8_validate(&u, 3);
        ASSERT_EQ(u, UTF_INVALID);
    }

    ASSERT(utf8_random_rune_allowed(0x41));
    ASSERT(utf8_random_rune_allowed(0x10000));
    ASSERT(!utf8_random_rune_allowed(0xD800));
    ASSERT(!utf8_random_rune_allowed(0xDFFF));
    ASSERT(!utf8_random_rune_allowed(UTF_INVALID));

    {
        int32 bad_offset;

        bad_offset = -1;
        ASSERT(utf8_valid(SL("Aé水"), &bad_offset));
        ASSERT_EQ(bad_offset, -1);

        bad_offset = -1;
        ASSERT(!utf8_valid("A\xC0\xAF", 3, &bad_offset));
        ASSERT_EQ(bad_offset, 1);

        ASSERT(utf8_has_bom("\xEF\xBB\xBFtext", 7));
        ASSERT(!utf8_has_bom("text", 4));
    }

    /* Test utf8_random_string generation and decoding validation */
    {
        char test_buf[256];

        /* Seed 205 used to produce UTF_INVALID before the exclusion below. */
        rand_int_seed(205);

        for (int32 i = 0; i < 50; i += 1) {
            int32 gen_len = utf8_random_string(test_buf, SIZEOF(test_buf), 10);
            int32 consumed = 0;

            ASSERT_GT(gen_len, 10);
            ASSERT_LT(gen_len, 256);
            ASSERT_EQ(test_buf[gen_len], 0);

            while (consumed < gen_len) {
                uint32 u;
                int32 dec_len = utf8_decode(test_buf + consumed,
                                            gen_len - consumed, &u);
                ASSERT_GT(dec_len, 0);
                ASSERT(u != UTF_INVALID);
                consumed += dec_len;
            }
            ASSERT_EQ(consumed, gen_len);
            PRINTLN(test_buf);
        }
        fmt_printf("utf8_random_string validation successful.\n");
    }

    exit(EXIT_SUCCESS);
}

#endif /* TESTING_utf8 */

#endif /* UTF8_C */

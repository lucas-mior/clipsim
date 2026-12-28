// SPDX-License-Identifier: AGPL
// Copyright (c) 2026 Lucas Mior

#if !defined(FUZZY_C)
#define FUZZY_C

#if !defined(TESTING_fuzzy)
  #if defined(__INCLUDE_LEVEL__) && (__INCLUDE_LEVEL__ == 0)
  #define TESTING_fuzzy 1
  #else
  #define TESTING_fuzzy 0
  #endif
#endif

#include "cbase.h"

#define FUZZY_MAX_PATTERN 128

enum FuzzyPoints {
    FUZZY_POINTS_IDENTICAL = 1,
    FUZZY_POINTS_WORD_START = 6,
    FUZZY_POINTS_CONSECUTIVE = 8,
    FUZZY_POINTS_MATCH = 16,
    /* Larger than the penalty for the length, which only breaks ties. */
    FUZZY_POINTS_SCALE = 256,
};

static uint32
fuzzy_fold(uint32 rune) {
    if (rune == '_' || rune == '-') {
        return ' ';
    }
    if (rune < 0x80) {
        return (uint32)ascii_to_lower((char)rune);
    }
    return rune;
}

/* Score how well the pattern matches the text, for sorting search results.
 * All characters of the pattern must appear in the text, in order. Return 0 if
 * they do not, otherwise a positive score, larger for better matches:
 * consecutive characters, starts of words, identical characters and short
 * texts. ASCII letters match regardless of case, and ' ', '_' and '-' match
 * each other. An empty pattern matches any text, and one longer than
 * FUZZY_MAX_PATTERN characters matches none.
 */
static int32
fuzzy_score(char *text, int32 text_len, char *pattern, int32 pattern_len) {
    uint32 runes[FUZZY_MAX_PATTERN];
    /* Scores of the best match of the pattern up to each character: anywhere
     * in the text so far, and ending exactly at the previous character. */
    int32 best[FUZZY_MAX_PATTERN] = {0};
    int32 ending[FUZZY_MAX_PATTERN] = {0};
    int32 npattern = 0;
    int32 ntext = 0;
    uint32 previous = ' ';

    ASSERT_GE(text_len, 0);
    ASSERT_GE(pattern_len, 0);

    if (pattern_len <= 0) {
        return 1;
    }
    if (pattern_len > text_len) {
        return 0;
    }

    for (int32 i = 0; i < pattern_len; npattern += 1) {
        if (npattern >= FUZZY_MAX_PATTERN) {
            return 0;
        }
        i += utf8_decode(pattern + i, pattern_len - i, &runes[npattern]);
    }

    for (int32 i = 0; i < text_len; ntext += 1) {
        uint32 rune;
        int32 points = FUZZY_POINTS_MATCH;

        i += utf8_decode(text + i, text_len - i, &rune);
        if ((previous < 0x80 && !is_alnum((int32)previous))
            || (BETWEEN(previous, 'a', 'z') && BETWEEN(rune, 'A', 'Z'))) {
            points += FUZZY_POINTS_WORD_START;
        }

        /* Backwards, because each score depends on the previous score of the
         * character before it. */
        for (int32 j = npattern - 1; j >= 0; j -= 1) {
            int32 score = 0;

            if (fuzzy_fold(runes[j]) != fuzzy_fold(rune)) {
                ending[j] = 0;
                continue;
            }
            if (j > 0) {
                score = best[j - 1];
                if (score == 0) {
                    ending[j] = 0;
                    continue;
                }
                if (ending[j - 1] > 0) {
                    score = MAX(score,
                                ending[j - 1] + FUZZY_POINTS_CONSECUTIVE);
                }
            }
            score += points;
            if (runes[j] == rune) {
                score += FUZZY_POINTS_IDENTICAL;
            }
            ending[j] = score;
            best[j] = MAX(best[j], score);
        }
        previous = rune;
    }

    if (best[npattern - 1] == 0) {
        return 0;
    }
    return best[npattern - 1]*FUZZY_POINTS_SCALE
           - MIN(ntext - npattern, FUZZY_POINTS_SCALE - 1);
}

#if 0 == TESTING_fuzzy
static inline void
fuzzy_functions_sink(void) {
    (void)fuzzy_functions_sink;
    (void)fuzzy_score;
    return;
}
#endif

#if TESTING_fuzzy
#define CBASE_IMPLEMENT
#include "cbase.h"

/* The texts must be sorted from the best match to the worst. */
static void
fuzzy_test_order(char *pattern, char **texts, int32 ntexts) {
    int32 pattern_len = strlen32(pattern);
    int32 previous = INT32_MAX;

    for (int32 i = 0; i < ntexts; i += 1) {
        int32 score = fuzzy_score(texts[i], strlen32(texts[i]),
                                  pattern, pattern_len);

        ASSERT_GT(score, 0);
        ASSERT_LT_VAR(score, previous);
        previous = score;
    }
    return;
}

int
main(void) {
    char many[FUZZY_MAX_PATTERN + 1];

    ASSERT_GT(fuzzy_score(SL("pressure"), SL("prs")), 0);
    ASSERT_EQ(fuzzy_score(SL("pressure"), SL("psp")), 0);
    ASSERT_EQ(fuzzy_score(SL("pressure"), SL("pressures")), 0);
    ASSERT_EQ(fuzzy_score(SL("pressure"), SL("x")), 0);
    ASSERT_EQ(fuzzy_score(SL(""), SL("x")), 0);
    ASSERT_GT(fuzzy_score(SL("pressure"), SL("")), 0);
    ASSERT_GT(fuzzy_score(SL(""), SL("")), 0);

    /* The lengths delimit the strings. */
    ASSERT_EQ(fuzzy_score("pressure", 4, SL("su")), 0);
    ASSERT_GT(fuzzy_score("pressure", 6, "sux", 2), 0);

    {
        char *texts[] = {
            "wf", "wf_est", "plant.wf_est", "water_flow", "swift",
        };

        fuzzy_test_order("wf", texts, LENGTH(texts));
    }
    {
        char *texts[] = {"Vwt", "vwt", "VesselWaterTemp", "overwrite_t",};

        fuzzy_test_order("Vwt", texts, LENGTH(texts));
    }
    {
        /* The best match is not the first one in the text. */
        char *texts[] = {"steam_temp", "steam_time_pump"};

        fuzzy_test_order("temp", texts, LENGTH(texts));
    }

    {
        /* Any separator is almost as good as the same one. */
        char *texts[] = {"time tol", "time_tol", "time_a_tol", "timely tool",};

        fuzzy_test_order("time tol", texts, LENGTH(texts));
    }
    ASSERT_EQ(fuzzy_score(SL("time_tol"), SL("time tol")),
              fuzzy_score(SL("time-tol"), SL("time tol")));
    ASSERT_GT(fuzzy_score(SL("time tol"), SL("time_tol")), 0);
    ASSERT_GT(fuzzy_score(SL("time_tol"), SL("time-tol")), 0);
    ASSERT_EQ(fuzzy_score(SL("time.tol"), SL("time tol")), 0);

    /* The first bytes of these characters are equal. */
    ASSERT_EQ(fuzzy_score(SL("β"), SL("α")), 0);
    /* The bytes of the pattern appear in order, but not as a character. */
    ASSERT_EQ(fuzzy_score(SL("βñ"), SL("α")), 0);
    ASSERT_GT(fuzzy_score(SL("dα_dt"), SL("αt")), 0);

    memset64(many, 'a', SIZEOF(many));
    ASSERT_GT(fuzzy_score(many, LENGTH(many), many, FUZZY_MAX_PATTERN), 0);
    ASSERT_EQ(fuzzy_score(many, LENGTH(many), many, LENGTH(many)), 0);

    exit(EXIT_SUCCESS);
}
#endif /* TESTING_fuzzy */

#endif /* FUZZY_C */

#ifndef UNIT_TEST_H_
#define UNIT_TEST_H_

/*
 * Minimal unit test helpers. Each test file is one executable: call the test
 * functions with RUN_TEST() and return ut_summary() from main(). A failed
 * check is reported and the test continues.
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

static int ut_tests_run = 0;
static int ut_tests_failed = 0;
static int ut_current_failed = 0;
static const char *ut_current_test = "";

#define UT_FAIL(...)                                                         \
    do {                                                                     \
        fprintf(stderr, "%s:%d: %s: ", __FILE__, __LINE__, ut_current_test); \
        fprintf(stderr, __VA_ARGS__);                                        \
        fputc('\n', stderr);                                                 \
        ut_current_failed = 1;                                               \
    } while (0)

#define CHECK(condition)                                       \
    do {                                                       \
        if (!(condition)) {                                    \
            UT_FAIL("check failed: %s", #condition);           \
        }                                                      \
    } while (0)

#define CHECK_INT_EQ(expected, actual)                                         \
    do {                                                                       \
        long long ut_e = (long long)(expected);                                \
        long long ut_a = (long long)(actual);                                  \
        if (ut_e != ut_a) {                                                    \
            UT_FAIL("%s: expected %lld, got %lld", #actual, ut_e, ut_a);       \
        }                                                                      \
    } while (0)

#define CHECK_DOUBLE_NEAR(expected, actual, tolerance)                         \
    do {                                                                       \
        double ut_e = (expected);                                              \
        double ut_a = (actual);                                                \
        if (!(fabs(ut_e - ut_a) <= (tolerance))) {                             \
            UT_FAIL("%s: expected %g, got %g", #actual, ut_e, ut_a);           \
        }                                                                      \
    } while (0)

#define CHECK_STR_EQ(expected, actual)                                         \
    do {                                                                       \
        const char *ut_e = (expected);                                         \
        const char *ut_a = (actual);                                           \
        if (ut_a == NULL || strcmp(ut_e, ut_a) != 0) {                         \
            UT_FAIL("%s: expected \"%s\", got \"%s\"", #actual, ut_e,          \
                    ut_a ? ut_a : "(null)");                                   \
        }                                                                      \
    } while (0)

#define CHECK_STR_CONTAINS(haystack, needle)                                   \
    do {                                                                       \
        const char *ut_h = (haystack);                                         \
        const char *ut_n = (needle);                                           \
        if (ut_h == NULL || strstr(ut_h, ut_n) == NULL) {                      \
            UT_FAIL("%s: \"%s\" not found in \"%s\"", #haystack, ut_n,         \
                    ut_h ? ut_h : "(null)");                                   \
        }                                                                      \
    } while (0)

#define RUN_TEST(test_function)                                                \
    do {                                                                       \
        ut_current_test = #test_function;                                      \
        ut_current_failed = 0;                                                 \
        test_function();                                                       \
        ut_tests_run++;                                                        \
        if (ut_current_failed) {                                               \
            ut_tests_failed++;                                                 \
            printf("FAIL %s\n", #test_function);                               \
        } else {                                                               \
            printf("ok   %s\n", #test_function);                               \
        }                                                                      \
    } while (0)

static inline int ut_summary(void)
{
    printf("%d tests, %d failed\n", ut_tests_run, ut_tests_failed);
    return ut_tests_failed == 0 ? 0 : 1;
}

#endif /* UNIT_TEST_H_ */

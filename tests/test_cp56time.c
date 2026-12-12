#include <stdlib.h>
#include <time.h>

#include "cp56time.h"

#include "unit_test.h"

/* Central European time as POSIX TZ string, works without tzdata */
#define TZ_CET "CET-1CEST,M3.5.0,M10.5.0/3"

#define WINTER_NOON_UTC_MS (1705320000000ULL) /* 2024-01-15T12:00:00Z */
#define SUMMER_NOON_UTC_MS (1721044800000ULL) /* 2024-07-15T12:00:00Z */

static void set_timezone(const char *tz)
{
    setenv("TZ", tz, 1);
    tzset();
}

static void set_fields(CP56Time2a time, int year, int month, int day, int hour, int minute, int second)
{
    CP56Time2a_setFromMsTimestamp(time, 0);
    CP56Time2a_setYear(time, year);
    CP56Time2a_setMonth(time, month);
    CP56Time2a_setDayOfMonth(time, day);
    CP56Time2a_setHour(time, hour);
    CP56Time2a_setMinute(time, minute);
    CP56Time2a_setSecond(time, second);
}

static void test_local_winter_time(void)
{
    set_timezone(TZ_CET);
    struct sCP56Time2a time;

    cp56time_set_local(&time, WINTER_NOON_UTC_MS + 123);

    CHECK_INT_EQ(24, CP56Time2a_getYear(&time));
    CHECK_INT_EQ(1, CP56Time2a_getMonth(&time));
    CHECK_INT_EQ(15, CP56Time2a_getDayOfMonth(&time));
    CHECK_INT_EQ(13, CP56Time2a_getHour(&time));
    CHECK_INT_EQ(0, CP56Time2a_getMinute(&time));
    CHECK_INT_EQ(0, CP56Time2a_getSecond(&time));
    CHECK_INT_EQ(123, CP56Time2a_getMillisecond(&time));
    CHECK(!CP56Time2a_isSummerTime(&time));
}

static void test_local_summer_time(void)
{
    set_timezone(TZ_CET);
    struct sCP56Time2a time;

    cp56time_set_local(&time, SUMMER_NOON_UTC_MS);

    CHECK_INT_EQ(7, CP56Time2a_getMonth(&time));
    CHECK_INT_EQ(14, CP56Time2a_getHour(&time));
    CHECK(CP56Time2a_isSummerTime(&time));
}

static void test_local_time_in_utc(void)
{
    set_timezone("UTC0");
    struct sCP56Time2a time;

    cp56time_set_local(&time, SUMMER_NOON_UTC_MS);

    CHECK_INT_EQ(12, CP56Time2a_getHour(&time));
    CHECK(!CP56Time2a_isSummerTime(&time));
}

static void test_now_is_current_time(void)
{
    set_timezone("UTC0");
    struct sCP56Time2a now;

    time_t before = time(NULL);
    cp56time_set_now(&now);
    time_t after = time(NULL);

    uint64_t timestamp_s = CP56Time2a_toMsTimestamp(&now) / 1000;
    CHECK((uint64_t)before <= timestamp_s && timestamp_s <= (uint64_t)after);
}

static void test_format_summer_time(void)
{
    set_timezone(TZ_CET);
    struct sCP56Time2a time;
    char buffer[100];

    set_fields(&time, 24, 7, 15, 14, 30, 5);

    CHECK(cp56time_format(&time, buffer, sizeof(buffer)));
    CHECK_STR_EQ("2024-07-15T14:30:05+0200", buffer);
}

static void test_format_winter_time(void)
{
    set_timezone(TZ_CET);
    struct sCP56Time2a time;
    char buffer[100];

    set_fields(&time, 24, 1, 15, 8, 0, 59);

    CHECK(cp56time_format(&time, buffer, sizeof(buffer)));
    CHECK_STR_EQ("2024-01-15T08:00:59+0100", buffer);
}

static void test_format_buffer_too_small(void)
{
    set_timezone("UTC0");
    struct sCP56Time2a time;
    char buffer[10];

    set_fields(&time, 24, 1, 15, 8, 0, 0);

    CHECK(!cp56time_format(&time, buffer, sizeof(buffer)));
}

int main(void)
{
    RUN_TEST(test_local_winter_time);
    RUN_TEST(test_local_summer_time);
    RUN_TEST(test_local_time_in_utc);
    RUN_TEST(test_now_is_current_time);
    RUN_TEST(test_format_summer_time);
    RUN_TEST(test_format_winter_time);
    RUN_TEST(test_format_buffer_too_small);
    return ut_summary();
}

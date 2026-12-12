#include <stdlib.h>
#include <time.h>

#include "clock_sync.h"

#include "test_support.h"
#include "unit_test.h"

static void test_received_time_is_written(void)
{
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
    tzset();

    struct sCP56Time2a time;
    CP56Time2a_setFromMsTimestamp(&time, 0);
    CP56Time2a_setYear(&time, 24);
    CP56Time2a_setMonth(&time, 7);
    CP56Time2a_setDayOfMonth(&time, 15);
    CP56Time2a_setHour(&time, 14);
    CP56Time2a_setMinute(&time, 30);
    CP56Time2a_setSecond(&time, 0);

    FakeConnection fake;
    IMasterConnection connection = fake_connection_init(&fake);

    capture_begin();
    CHECK(clock_sync_handler(NULL, connection, NULL, &time));
    CHECK_STR_EQ("{\"type\":\"C_CS_NA_1\",\"value\":\"2024-07-15T14:30:00+0200\"}\n", capture_end());

    /* the confirmation is sent by the library */
    CHECK_INT_EQ(0, fake.sent.count);
    fake_connection_free(&fake);
}

int main(void)
{
    RUN_TEST(test_received_time_is_written);
    return ut_summary();
}

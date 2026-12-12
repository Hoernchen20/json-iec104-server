#include <time.h>

#include "hal_time.h"

#include "cp56time.h"

#define MS_PER_S (1000)

void cp56time_set_local(CP56Time2a time, uint64_t timestamp_ms)
{
    time_t timestamp_s = timestamp_ms / MS_PER_S;
    struct tm local = {0};

    localtime_r(&timestamp_s, &local);

    CP56Time2a_setFromMsTimestamp(time, timestamp_ms + local.tm_gmtoff * MS_PER_S);
    CP56Time2a_setSummerTime(time, local.tm_isdst > 0);
}

void cp56time_set_now(CP56Time2a time)
{
    cp56time_set_local(time, Hal_getTimeInMs());
}

bool cp56time_format(const CP56Time2a time, char *buffer, size_t size)
{
    struct tm local = {0};

    local.tm_sec = CP56Time2a_getSecond(time);
    local.tm_min = CP56Time2a_getMinute(time);
    local.tm_hour = CP56Time2a_getHour(time);
    local.tm_mday = CP56Time2a_getDayOfMonth(time);
    local.tm_mon = CP56Time2a_getMonth(time) - 1;
    local.tm_year = CP56Time2a_getYear(time) + 100;
    local.tm_isdst = -1; /* let mktime() decide, only needed for the UTC offset */

    mktime(&local);

    return strftime(buffer, size, "%FT%X%z", &local) > 0;
}

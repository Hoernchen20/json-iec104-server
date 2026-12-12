#include <stdio.h>
#include <stdlib.h>

#include "cp56time.h"
#include "output.h"
#include "server_config.h"

#include "clock_sync.h"

#ifdef CLOCKSYNC_FROM_IEC
static void set_system_time(const char *iso_time)
{
    char command[200];

    snprintf(command, sizeof(command), "sudo /bin/date --set=\"%s\" >/dev/null", iso_time);
    if (system(command)) {
        output_warn("set system time failed");
    } else {
        output_info("set system time success");
    }
}
#endif /* CLOCKSYNC_FROM_IEC */

bool clock_sync_handler(void *parameter, IMasterConnection connection, CS101_ASDU asdu, CP56Time2a new_time)
{
    char buffer[100];

    cp56time_format(new_time, buffer, sizeof(buffer));
    output_line("{\"type\":\"C_CS_NA_1\",\"value\":\"%s\"}", buffer);

#ifdef CLOCKSYNC_FROM_IEC
    set_system_time(buffer);
#endif /* CLOCKSYNC_FROM_IEC */

    return true;
}

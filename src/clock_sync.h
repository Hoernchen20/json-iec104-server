#ifndef CLOCK_SYNC_H_
#define CLOCK_SYNC_H_

#include <stdbool.h>

#include "iec60870_slave.h"

/*
 * Handler for the clock synchronization command (C_CS_NA_1). Writes the
 * received time to the output, e.g. {"type":"C_CS_NA_1","value":"2024-06-01T12:30:00+0200"}
 * With CLOCKSYNC_FROM_IEC defined, the system time is set as well.
 */
bool clock_sync_handler(void *parameter, IMasterConnection connection, CS101_ASDU asdu, CP56Time2a new_time);

#endif /* CLOCK_SYNC_H_ */

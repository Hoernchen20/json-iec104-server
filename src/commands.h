#ifndef COMMANDS_H_
#define COMMANDS_H_

#include <stdbool.h>

#include "iec60870_slave.h"

/*
 * Handler for all ASDUs without a dedicated handler. Accepts the commands
 * C_SC_NA_1, C_DC_NA_1 and C_SE_NA_1 within the configured address ranges,
 * confirms them and writes them to the output, e.g.
 * {"type":"C_SC_NA_1","address":0,"value":1,"qualifier":0}
 * Everything else is answered with a negative cause of transmission.
 */
bool commands_asdu_handler(void *parameter, IMasterConnection connection, CS101_ASDU asdu);

#endif /* COMMANDS_H_ */

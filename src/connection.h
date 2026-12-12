#ifndef CONNECTION_H_
#define CONNECTION_H_

#include <stdbool.h>

#include "cs104_slave.h"

/* Accept only connections from IP_ADDRESS_FER_1 and IP_ADDRESS_FER_2. */
bool connection_request_handler(void *parameter, const char *ip_address);

/* Write STARTDT/STOPDT events to the output. */
void connection_event_handler(void *parameter, IMasterConnection connection, CS104_PeerConnectionEvent event);

#endif /* CONNECTION_H_ */

#ifndef IEC_SERVER_H_
#define IEC_SERVER_H_

#include "cs104_slave.h"

/*
 * Create the IEC 60870-5-104 server with the settings from server_config.h:
 * local address, one redundancy group for both FERs and all handlers.
 * The server is not started yet.
 */
CS104_Slave iec_server_create(void);

#endif /* IEC_SERVER_H_ */

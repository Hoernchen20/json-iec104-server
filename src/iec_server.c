#include "clock_sync.h"
#include "commands.h"
#include "connection.h"
#include "interrogation.h"
#include "server_config.h"

#include "iec_server.h"

#define MAX_LOW_PRIORITY_QUEUE_SIZE  (100)
#define MAX_HIGH_PRIORITY_QUEUE_SIZE (100)

CS104_Slave iec_server_create(void)
{
    CS104_Slave slave = CS104_Slave_create(MAX_LOW_PRIORITY_QUEUE_SIZE, MAX_HIGH_PRIORITY_QUEUE_SIZE);
    if (slave == NULL) {
        return NULL;
    }

    CS104_Slave_setLocalAddress(slave, IP_ADDRESS_LOCAL);
    CS104_Slave_setServerMode(slave, CS104_MODE_MULTIPLE_REDUNDANCY_GROUPS);

    CS104_RedundancyGroup group = CS104_RedundancyGroup_create("red-group-1");
    CS104_RedundancyGroup_addAllowedClient(group, IP_ADDRESS_FER_1);
    CS104_RedundancyGroup_addAllowedClient(group, IP_ADDRESS_FER_2);
    CS104_Slave_addRedundancyGroup(slave, group);

    CS104_Slave_setClockSyncHandler(slave, clock_sync_handler, NULL);
    CS104_Slave_setInterrogationHandler(slave, interrogation_handler, NULL);
    CS104_Slave_setASDUHandler(slave, commands_asdu_handler, NULL);
    CS104_Slave_setConnectionRequestHandler(slave, connection_request_handler, NULL);
    CS104_Slave_setConnectionEventHandler(slave, connection_event_handler, NULL);

    return slave;
}

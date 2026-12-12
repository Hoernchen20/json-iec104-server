#include <string.h>

#include "output.h"
#include "server_config.h"

#include "connection.h"

bool connection_request_handler(void *parameter, const char *ip_address)
{
    if (strcmp(ip_address, IP_ADDRESS_FER_1) == 0 || strcmp(ip_address, IP_ADDRESS_FER_2) == 0) {
        output_info("accept connection from %s", ip_address);
        return true;
    }

    output_warn("deny connection from %s", ip_address);
    return false;
}

void connection_event_handler(void *parameter, IMasterConnection connection, CS104_PeerConnectionEvent event)
{
    switch (event) {
    case CS104_CON_EVENT_ACTIVATED:
        output_info("received STARTDT_CON");
        break;
    case CS104_CON_EVENT_DEACTIVATED:
        output_info("received STOPDT_CON");
        break;
    case CS104_CON_EVENT_CONNECTION_OPENED:
    case CS104_CON_EVENT_CONNECTION_CLOSED:
        break;
    }
}

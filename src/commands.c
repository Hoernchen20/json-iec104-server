#include <stddef.h>

#include "output.h"
#include "server_config.h"

#include "commands.h"

typedef struct {
    IEC60870_5_TypeID type;
    int base_address;
    int count;
} CommandRange;

static const CommandRange command_ranges[] = {
    { C_SC_NA_1, BASE_ADDRESS_C_SC_NA_1, NUMBERS_OF_C_SC_NA_1 },
    { C_DC_NA_1, BASE_ADDRESS_C_DC_NA_1, NUMBERS_OF_C_DC_NA_1 },
    { C_SE_NA_1, BASE_ADDRESS_C_SE_NA_1, NUMBERS_OF_C_SE_NA_1 },
};

static const CommandRange *find_command_range(IEC60870_5_TypeID type)
{
    for (size_t i = 0; i < sizeof(command_ranges) / sizeof(command_ranges[0]); i++) {
        if (command_ranges[i].type == type) {
            return &command_ranges[i];
        }
    }
    return NULL;
}

static void reply(IMasterConnection connection, CS101_ASDU asdu, CS101_CauseOfTransmission cot)
{
    CS101_ASDU_setCOT(asdu, cot);
    IMasterConnection_sendASDU(connection, asdu);
}

static void output_command(IEC60870_5_TypeID type, InformationObject io, int index)
{
    switch (type) {
    case C_SC_NA_1:
        output_line("{\"type\":\"C_SC_NA_1\",\"address\":%d,\"value\":%d,\"qualifier\":%d}",
                    index, SingleCommand_getState((SingleCommand) io), SingleCommand_getQU((SingleCommand) io));
        break;
    case C_DC_NA_1:
        output_line("{\"type\":\"C_DC_NA_1\",\"address\":%d,\"value\":%d,\"qualifier\":%d}",
                    index, DoubleCommand_getState((DoubleCommand) io), DoubleCommand_getQU((DoubleCommand) io));
        break;
    case C_SE_NA_1:
        output_line("{\"type\":\"C_SE_NA_1\",\"address\":%d,\"value\":%f,\"qualifier\":%d}",
                    index, SetpointCommandNormalized_getValue((SetpointCommandNormalized) io),
                    SetpointCommandNormalized_getQL((SetpointCommandNormalized) io));
        break;
    default:
        break;
    }
}

static void handle_command(IMasterConnection connection, CS101_ASDU asdu, const CommandRange *range,
                           InformationObject io)
{
    int object_address = InformationObject_getObjectAddress(io);
    int index = object_address - range->base_address;

    if (index < 0 || index >= range->count) {
        reply(connection, asdu, CS101_COT_UNKNOWN_IOA);
        output_warn("received address not in range: %d", object_address);
        return;
    }

    reply(connection, asdu, CS101_COT_ACTIVATION_CON);
    output_command(range->type, io, index);
    reply(connection, asdu, CS101_COT_ACTIVATION_TERMINATION);
}

bool commands_asdu_handler(void *parameter, IMasterConnection connection, CS101_ASDU asdu)
{
    if (CS101_ASDU_getCOT(asdu) != CS101_COT_ACTIVATION) {
        reply(connection, asdu, CS101_COT_UNKNOWN_COT);
        return true;
    }

    IEC60870_5_TypeID type = CS101_ASDU_getTypeID(asdu);
    const CommandRange *range = find_command_range(type);
    InformationObject io = (range != NULL) ? CS101_ASDU_getElement(asdu, 0) : NULL;

    if (io == NULL) {
        reply(connection, asdu, CS101_COT_UNKNOWN_TYPE_ID);
        output_warn("received unknown type id: %d", type);
        return true;
    }

    handle_command(connection, asdu, range, io);
    InformationObject_destroy(io);

    return true;
}

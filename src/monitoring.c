#include <stdbool.h>

#include "cp56time.h"
#include "output.h"

#include "monitoring.h"

int32_t monitoring_counter_value(double value)
{
    return (int32_t)((uint64_t)value % UINT32_MAX);
}

DatamodelResult monitoring_store(const DataMessage *message)
{
    DatamodelResult result;

    switch (message->type) {
    case M_SP_TB_1:
        result = datamodel_update_single_point(message->address, (bool)message->value, message->quality);
        break;
    case M_DP_TB_1:
        result = datamodel_update_double_point(message->address, (DoublePointValue)message->value, message->quality);
        break;
    case M_ME_TD_1:
        result = datamodel_update_measured_value(message->address, (float)message->value, message->quality);
        break;
    case M_IT_TB_1:
        result = datamodel_update_integrated_total(message->address, monitoring_counter_value(message->value));
        break;
    default:
        return DATAMODEL_UNCHANGED;
    }

    if (result == DATAMODEL_INVALID_INDEX) {
        output_error("address not in range");
    }

    return result;
}

static InformationObject create_information_object(const DataMessage *message, CP56Time2a time)
{
    switch (message->type) {
    case M_SP_TB_1:
        return (InformationObject) SinglePointWithCP56Time2a_create(
            NULL, BASE_ADDRESS_M_SP_TB_1 + message->address, (bool)message->value, message->quality, time);
    case M_DP_TB_1:
        return (InformationObject) DoublePointWithCP56Time2a_create(
            NULL, BASE_ADDRESS_M_DP_TB_1 + message->address, (DoublePointValue)message->value, message->quality, time);
    case M_ME_TD_1:
        return (InformationObject) MeasuredValueNormalizedWithCP56Time2a_create(
            NULL, BASE_ADDRESS_M_ME_TD_1 + message->address, (float)message->value, message->quality, time);
    default:
        return NULL;
    }
}

CS101_ASDU monitoring_create_asdu(CS101_AppLayerParameters parameters, const DataMessage *message, CP56Time2a time)
{
    InformationObject io = create_information_object(message, time);
    if (io == NULL) {
        return NULL;
    }

    CS101_ASDU asdu = CS101_ASDU_create(parameters, false, CS101_COT_SPONTANEOUS, ASDU, ASDU, false, false);
    CS101_ASDU_addInformationObject(asdu, io);
    InformationObject_destroy(io);

    return asdu;
}

static bool is_client_connected(CS104_Slave slave)
{
    return CS104_Slave_getOpenConnections(slave) > 0;
}

void monitoring_handle_message(CS104_Slave slave, const DataMessage *message)
{
    if (monitoring_store(message) != DATAMODEL_CHANGED || !is_client_connected(slave)) {
        return;
    }

    struct sCP56Time2a now;
    cp56time_set_now(&now);

    CS101_ASDU asdu = monitoring_create_asdu(CS104_Slave_getAppLayerParameters(slave), message, &now);
    if (asdu != NULL) {
        CS104_Slave_enqueueASDU(slave, asdu);
        CS101_ASDU_destroy(asdu);
    }
}

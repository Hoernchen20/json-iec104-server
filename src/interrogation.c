#include "asdu_batch.h"
#include "datamodel.h"
#include "output.h"

#include "interrogation.h"

static void send_to_connection(void *context, CS101_ASDU asdu)
{
    IMasterConnection_sendASDU((IMasterConnection) context, asdu);
}

static void begin_response(AsduBatch *batch, IMasterConnection connection)
{
    asdu_batch_begin(batch, IMasterConnection_getApplicationLayerParameters(connection),
                     CS101_COT_INTERROGATED_BY_STATION, send_to_connection, connection);
}

static void send_single_points(IMasterConnection connection)
{
    SinglePointData data[NUMBERS_OF_M_SP_TB_1];
    datamodel_get_single_points(data);

    AsduBatch batch;
    begin_response(&batch, connection);
    SinglePointInformation io = SinglePointInformation_create(NULL, 0, false, 0);
    for (int i = 0; i < NUMBERS_OF_M_SP_TB_1; i++) {
        SinglePointInformation_create(io, BASE_ADDRESS_M_SP_TB_1 + i, data[i].value, data[i].quality);
        asdu_batch_add(&batch, (InformationObject) io);
    }
    InformationObject_destroy((InformationObject) io);
    asdu_batch_end(&batch);
}

static void send_double_points(IMasterConnection connection)
{
    DoublePointData data[NUMBERS_OF_M_DP_TB_1];
    datamodel_get_double_points(data);

    AsduBatch batch;
    begin_response(&batch, connection);
    DoublePointInformation io = DoublePointInformation_create(NULL, 0, IEC60870_DOUBLE_POINT_OFF, 0);
    for (int i = 0; i < NUMBERS_OF_M_DP_TB_1; i++) {
        DoublePointInformation_create(io, BASE_ADDRESS_M_DP_TB_1 + i, data[i].value, data[i].quality);
        asdu_batch_add(&batch, (InformationObject) io);
    }
    InformationObject_destroy((InformationObject) io);
    asdu_batch_end(&batch);
}

static void send_measured_values(IMasterConnection connection)
{
    MeasuredValueData data[NUMBERS_OF_M_ME_TD_1];
    datamodel_get_measured_values(data);

    AsduBatch batch;
    begin_response(&batch, connection);
    MeasuredValueNormalized io = MeasuredValueNormalized_create(NULL, 0, 0.0f, 0);
    for (int i = 0; i < NUMBERS_OF_M_ME_TD_1; i++) {
        MeasuredValueNormalized_create(io, BASE_ADDRESS_M_ME_TD_1 + i, data[i].value, data[i].quality);
        asdu_batch_add(&batch, (InformationObject) io);
    }
    InformationObject_destroy((InformationObject) io);
    asdu_batch_end(&batch);
}

static void send_short_floats(IMasterConnection connection)
{
    MeasuredValueData data[NUMBERS_OF_M_ME_TF_1];
    datamodel_get_short_floats(data);

    AsduBatch batch;
    begin_response(&batch, connection);
    MeasuredValueShort io = MeasuredValueShort_create(NULL, 0, 0.0f, 0);
    for (int i = 0; i < NUMBERS_OF_M_ME_TF_1; i++) {
        MeasuredValueShort_create(io, BASE_ADDRESS_M_ME_TF_1 + i, data[i].value, data[i].quality);
        asdu_batch_add(&batch, (InformationObject) io);
    }
    InformationObject_destroy((InformationObject) io);
    asdu_batch_end(&batch);
}

static void send_scaled_values(IMasterConnection connection)
{
    ScaledValueData data[NUMBERS_OF_M_ME_TE_1];
    datamodel_get_scaled_values(data);

    AsduBatch batch;
    begin_response(&batch, connection);
    MeasuredValueScaled io = MeasuredValueScaled_create(NULL, 0, 0, 0);
    for (int i = 0; i < NUMBERS_OF_M_ME_TE_1; i++) {
        MeasuredValueScaled_create(io, BASE_ADDRESS_M_ME_TE_1 + i, data[i].value, data[i].quality);
        asdu_batch_add(&batch, (InformationObject) io);
    }
    InformationObject_destroy((InformationObject) io);
    asdu_batch_end(&batch);
}

bool interrogation_handler(void *parameter, IMasterConnection connection, CS101_ASDU asdu, uint8_t qoi)
{
    output_info("received interrogation for group %i", qoi);

    if (qoi != QOI_STATION_INTERROGATION) {
        IMasterConnection_sendACT_CON(connection, asdu, true);
        return true;
    }

    IMasterConnection_sendACT_CON(connection, asdu, false);
    send_single_points(connection);
    send_double_points(connection);
    send_measured_values(connection);
    send_short_floats(connection);
    send_scaled_values(connection);
    IMasterConnection_sendACT_TERM(connection, asdu);

    return true;
}

#include "monitoring.h"

#include "test_support.h"
#include "unit_test.h"

static DataMessage message(IEC60870_5_TypeID type, double value, int address, QualityDescriptor quality)
{
    DataMessage m = { .type = type, .value = value, .address = address, .quality = quality };
    return m;
}

static void test_counter_value(void)
{
    CHECK_INT_EQ(0, monitoring_counter_value(0.0));
    CHECK_INT_EQ(12345, monitoring_counter_value(12345.9));
    /* values are taken modulo UINT32_MAX */
    CHECK_INT_EQ(0, monitoring_counter_value(4294967295.0));
    CHECK_INT_EQ(1, monitoring_counter_value(4294967296.0));
}

static void test_store_reports_changes(void)
{
    datamodel_init();
    DataMessage sp = message(M_SP_TB_1, 1, 0, IEC60870_QUALITY_GOOD);
    DataMessage dp = message(M_DP_TB_1, IEC60870_DOUBLE_POINT_ON, 0, IEC60870_QUALITY_GOOD);
    DataMessage me = message(M_ME_TD_1, 0.5, 0, IEC60870_QUALITY_GOOD);
    DataMessage it = message(M_IT_TB_1, 99, 1, IEC60870_QUALITY_GOOD);

    CHECK_INT_EQ(DATAMODEL_CHANGED, monitoring_store(&sp));
    CHECK_INT_EQ(DATAMODEL_UNCHANGED, monitoring_store(&sp));
    CHECK_INT_EQ(DATAMODEL_CHANGED, monitoring_store(&dp));
    CHECK_INT_EQ(DATAMODEL_UNCHANGED, monitoring_store(&dp));
    CHECK_INT_EQ(DATAMODEL_CHANGED, monitoring_store(&me));
    CHECK_INT_EQ(DATAMODEL_UNCHANGED, monitoring_store(&me));
    CHECK_INT_EQ(DATAMODEL_CHANGED, monitoring_store(&it));

    struct sBinaryCounterReading counters[NUMBERS_OF_M_IT_TB_1];
    datamodel_get_integrated_totals(counters, 0);
    CHECK_INT_EQ(99, BinaryCounterReading_getValue(&counters[1]));
}

static void test_store_converts_values(void)
{
    datamodel_init();
    DataMessage sp = message(M_SP_TB_1, 2, 1, IEC60870_QUALITY_GOOD);
    DataMessage me = message(M_ME_TD_1, 0.1, 1, IEC60870_QUALITY_GOOD);
    monitoring_store(&sp);
    monitoring_store(&me);

    SinglePointData sps[NUMBERS_OF_M_SP_TB_1];
    MeasuredValueData mes[NUMBERS_OF_M_ME_TD_1];
    datamodel_get_single_points(sps);
    datamodel_get_measured_values(mes);
    CHECK(sps[1].value);
    CHECK_DOUBLE_NEAR(0.1, mes[1].value, 1e-7);
}

static void test_store_rejects_invalid_address(void)
{
    datamodel_init();
    IEC60870_5_TypeID types[] = { M_SP_TB_1, M_DP_TB_1, M_ME_TD_1, M_IT_TB_1 };
    int counts[] = { NUMBERS_OF_M_SP_TB_1, NUMBERS_OF_M_DP_TB_1, NUMBERS_OF_M_ME_TD_1, NUMBERS_OF_M_IT_TB_1 };

    for (int i = 0; i < 4; i++) {
        DataMessage below = message(types[i], 1, -1, IEC60870_QUALITY_GOOD);
        DataMessage above = message(types[i], 1, counts[i], IEC60870_QUALITY_GOOD);

        capture_begin();
        CHECK_INT_EQ(DATAMODEL_INVALID_INDEX, monitoring_store(&below));
        CHECK_INT_EQ(DATAMODEL_INVALID_INDEX, monitoring_store(&above));
        CHECK_STR_EQ("{\"error\":\"address not in range\"}\n{\"error\":\"address not in range\"}\n", capture_end());
    }
}

static void test_store_ignores_unsupported_type(void)
{
    DataMessage m = message(M_SP_NA_1, 1, 0, IEC60870_QUALITY_GOOD);

    capture_begin();
    CHECK_INT_EQ(DATAMODEL_UNCHANGED, monitoring_store(&m));
    CHECK_STR_EQ("", capture_end());
}

static void test_single_point_asdu(void)
{
    struct sCP56Time2a time;
    CP56Time2a_setFromMsTimestamp(&time, 1721044800123ULL);
    DataMessage m = message(M_SP_TB_1, 1, 4, IEC60870_QUALITY_INVALID);

    CS101_ASDU asdu = monitoring_create_asdu(test_parameters(), &m, &time);

    CHECK(asdu != NULL);
    CHECK_INT_EQ(M_SP_TB_1, CS101_ASDU_getTypeID(asdu));
    CHECK_INT_EQ(CS101_COT_SPONTANEOUS, CS101_ASDU_getCOT(asdu));
    CHECK_INT_EQ(ASDU, CS101_ASDU_getCA(asdu));
    CHECK_INT_EQ(1, CS101_ASDU_getNumberOfElements(asdu));

    SinglePointWithCP56Time2a io = (SinglePointWithCP56Time2a) CS101_ASDU_getElement(asdu, 0);
    CHECK_INT_EQ(BASE_ADDRESS_M_SP_TB_1 + 4, InformationObject_getObjectAddress((InformationObject) io));
    CHECK(SinglePointInformation_getValue((SinglePointInformation) io));
    CHECK_INT_EQ(IEC60870_QUALITY_INVALID, SinglePointInformation_getQuality((SinglePointInformation) io));
    CHECK_INT_EQ(1721044800123ULL, CP56Time2a_toMsTimestamp(SinglePointWithCP56Time2a_getTimestamp(io)));

    InformationObject_destroy((InformationObject) io);
    CS101_ASDU_destroy(asdu);
}

static void test_double_point_asdu(void)
{
    struct sCP56Time2a time;
    CP56Time2a_setFromMsTimestamp(&time, 0);
    DataMessage m = message(M_DP_TB_1, IEC60870_DOUBLE_POINT_ON, 0, IEC60870_QUALITY_GOOD);

    CS101_ASDU asdu = monitoring_create_asdu(test_parameters(), &m, &time);

    CHECK_INT_EQ(M_DP_TB_1, CS101_ASDU_getTypeID(asdu));
    DoublePointWithCP56Time2a io = (DoublePointWithCP56Time2a) CS101_ASDU_getElement(asdu, 0);
    CHECK_INT_EQ(BASE_ADDRESS_M_DP_TB_1, InformationObject_getObjectAddress((InformationObject) io));
    CHECK_INT_EQ(IEC60870_DOUBLE_POINT_ON, DoublePointInformation_getValue((DoublePointInformation) io));

    InformationObject_destroy((InformationObject) io);
    CS101_ASDU_destroy(asdu);
}

static void test_measured_value_asdu(void)
{
    struct sCP56Time2a time;
    CP56Time2a_setFromMsTimestamp(&time, 0);
    DataMessage m = message(M_ME_TD_1, -0.5, NUMBERS_OF_M_ME_TD_1 - 1, IEC60870_QUALITY_OVERFLOW);

    CS101_ASDU asdu = monitoring_create_asdu(test_parameters(), &m, &time);

    CHECK_INT_EQ(M_ME_TD_1, CS101_ASDU_getTypeID(asdu));
    MeasuredValueNormalizedWithCP56Time2a io = (MeasuredValueNormalizedWithCP56Time2a) CS101_ASDU_getElement(asdu, 0);
    CHECK_INT_EQ(BASE_ADDRESS_M_ME_TD_1 + NUMBERS_OF_M_ME_TD_1 - 1,
                 InformationObject_getObjectAddress((InformationObject) io));
    CHECK_DOUBLE_NEAR(-0.5, MeasuredValueNormalized_getValue((MeasuredValueNormalized) io), 1e-4);
    CHECK_INT_EQ(IEC60870_QUALITY_OVERFLOW, MeasuredValueNormalized_getQuality((MeasuredValueNormalized) io));

    InformationObject_destroy((InformationObject) io);
    CS101_ASDU_destroy(asdu);
}

static void test_integrated_totals_have_no_spontaneous_asdu(void)
{
    struct sCP56Time2a time;
    CP56Time2a_setFromMsTimestamp(&time, 0);
    DataMessage m = message(M_IT_TB_1, 1, 0, IEC60870_QUALITY_GOOD);

    CHECK(monitoring_create_asdu(test_parameters(), &m, &time) == NULL);
}

static void test_handle_message_without_client_only_stores(void)
{
    datamodel_init();
    CS104_Slave slave = CS104_Slave_create(10, 10); /* not started: no client connected */
    DataMessage m = message(M_SP_TB_1, 1, 2, IEC60870_QUALITY_GOOD);

    monitoring_handle_message(slave, &m);

    SinglePointData sps[NUMBERS_OF_M_SP_TB_1];
    datamodel_get_single_points(sps);
    CHECK(sps[2].value);

    CS104_Slave_destroy(slave);
}

int main(void)
{
    RUN_TEST(test_counter_value);
    RUN_TEST(test_store_reports_changes);
    RUN_TEST(test_store_converts_values);
    RUN_TEST(test_store_rejects_invalid_address);
    RUN_TEST(test_store_ignores_unsupported_type);
    RUN_TEST(test_single_point_asdu);
    RUN_TEST(test_double_point_asdu);
    RUN_TEST(test_measured_value_asdu);
    RUN_TEST(test_integrated_totals_have_no_spontaneous_asdu);
    RUN_TEST(test_handle_message_without_client_only_stores);
    return ut_summary();
}

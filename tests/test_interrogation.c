#include "datamodel.h"
#include "interrogation.h"

#include "test_support.h"
#include "unit_test.h"

/* (249 bytes - 6 bytes header) / (3 bytes IOA + 2 bytes value + 1 byte QDS) */
#define MEASURED_VALUES_PER_ASDU (40)

static CS101_ASDU create_interrogation(uint8_t qoi)
{
    CS101_ASDU asdu = CS101_ASDU_create(test_parameters(), false, CS101_COT_ACTIVATION, 0, ASDU, false, false);
    InformationObject io = (InformationObject) InterrogationCommand_create(NULL, 0, qoi);
    CS101_ASDU_addInformationObject(asdu, io);
    InformationObject_destroy(io);
    return asdu;
}

static void test_station_interrogation(void)
{
    datamodel_init();
    datamodel_update_single_point(1, true, IEC60870_QUALITY_GOOD);
    datamodel_update_double_point(4, IEC60870_DOUBLE_POINT_ON, IEC60870_QUALITY_BLOCKED);
    datamodel_update_measured_value(NUMBERS_OF_M_ME_TD_1 - 1, 0.75f, IEC60870_QUALITY_GOOD);
    datamodel_update_short_float(2, 1234.5f, IEC60870_QUALITY_INVALID);
    datamodel_update_scaled_value(NUMBERS_OF_M_ME_TE_1 - 1, -300, IEC60870_QUALITY_GOOD);

    FakeConnection fake;
    IMasterConnection connection = fake_connection_init(&fake);
    CS101_ASDU request = create_interrogation(QOI_STATION_INTERROGATION);

    capture_begin();
    CHECK(interrogation_handler(NULL, connection, request, QOI_STATION_INTERROGATION));
    CHECK_STR_EQ("{\"info\":\"received interrogation for group 20\"}\n", capture_end());

    /* ACT_CON, single points, double points, 2x measured values, short floats, scaled values, ACT_TERM */
    CHECK_INT_EQ(8, fake.sent.count);
    if (fake.sent.count == 8) {
        CS101_ASDU *sent = fake.sent.asdus;

        CHECK_INT_EQ(CS101_COT_ACTIVATION_CON, CS101_ASDU_getCOT(sent[0]));
        CHECK(!CS101_ASDU_isNegative(sent[0]));

        for (int i = 1; i <= 6; i++) {
            CHECK_INT_EQ(CS101_COT_INTERROGATED_BY_STATION, CS101_ASDU_getCOT(sent[i]));
        }

        CHECK_INT_EQ(M_SP_NA_1, CS101_ASDU_getTypeID(sent[1]));
        CHECK_INT_EQ(NUMBERS_OF_M_SP_TB_1, CS101_ASDU_getNumberOfElements(sent[1]));
        SinglePointInformation sp = (SinglePointInformation) CS101_ASDU_getElement(sent[1], 1);
        CHECK_INT_EQ(BASE_ADDRESS_M_SP_TB_1 + 1, InformationObject_getObjectAddress((InformationObject) sp));
        CHECK(SinglePointInformation_getValue(sp));
        InformationObject_destroy((InformationObject) sp);

        CHECK_INT_EQ(M_DP_NA_1, CS101_ASDU_getTypeID(sent[2]));
        CHECK_INT_EQ(NUMBERS_OF_M_DP_TB_1, CS101_ASDU_getNumberOfElements(sent[2]));
        DoublePointInformation dp = (DoublePointInformation) CS101_ASDU_getElement(sent[2], 4);
        CHECK_INT_EQ(BASE_ADDRESS_M_DP_TB_1 + 4, InformationObject_getObjectAddress((InformationObject) dp));
        CHECK_INT_EQ(IEC60870_DOUBLE_POINT_ON, DoublePointInformation_getValue(dp));
        CHECK_INT_EQ(IEC60870_QUALITY_BLOCKED, DoublePointInformation_getQuality(dp));
        InformationObject_destroy((InformationObject) dp);

        CHECK_INT_EQ(M_ME_NA_1, CS101_ASDU_getTypeID(sent[3]));
        CHECK_INT_EQ(M_ME_NA_1, CS101_ASDU_getTypeID(sent[4]));
        CHECK_INT_EQ(MEASURED_VALUES_PER_ASDU, CS101_ASDU_getNumberOfElements(sent[3]));
        CHECK_INT_EQ(NUMBERS_OF_M_ME_TD_1 - MEASURED_VALUES_PER_ASDU, CS101_ASDU_getNumberOfElements(sent[4]));
        int last = CS101_ASDU_getNumberOfElements(sent[4]) - 1;
        MeasuredValueNormalized me = (MeasuredValueNormalized) CS101_ASDU_getElement(sent[4], last);
        CHECK_INT_EQ(BASE_ADDRESS_M_ME_TD_1 + NUMBERS_OF_M_ME_TD_1 - 1,
                     InformationObject_getObjectAddress((InformationObject) me));
        CHECK_DOUBLE_NEAR(0.75, MeasuredValueNormalized_getValue(me), 1e-4);
        InformationObject_destroy((InformationObject) me);

        CHECK_INT_EQ(M_ME_NC_1, CS101_ASDU_getTypeID(sent[5]));
        CHECK_INT_EQ(NUMBERS_OF_M_ME_TF_1, CS101_ASDU_getNumberOfElements(sent[5]));
        MeasuredValueShort mf = (MeasuredValueShort) CS101_ASDU_getElement(sent[5], 2);
        CHECK_INT_EQ(BASE_ADDRESS_M_ME_TF_1 + 2, InformationObject_getObjectAddress((InformationObject) mf));
        CHECK_DOUBLE_NEAR(1234.5, MeasuredValueShort_getValue(mf), 0.0);
        CHECK_INT_EQ(IEC60870_QUALITY_INVALID, MeasuredValueShort_getQuality(mf));
        InformationObject_destroy((InformationObject) mf);

        CHECK_INT_EQ(M_ME_NB_1, CS101_ASDU_getTypeID(sent[6]));
        CHECK_INT_EQ(NUMBERS_OF_M_ME_TE_1, CS101_ASDU_getNumberOfElements(sent[6]));
        MeasuredValueScaled ms = (MeasuredValueScaled) CS101_ASDU_getElement(sent[6], NUMBERS_OF_M_ME_TE_1 - 1);
        CHECK_INT_EQ(BASE_ADDRESS_M_ME_TE_1 + NUMBERS_OF_M_ME_TE_1 - 1,
                     InformationObject_getObjectAddress((InformationObject) ms));
        CHECK_INT_EQ(-300, MeasuredValueScaled_getValue(ms));
        InformationObject_destroy((InformationObject) ms);

        CHECK_INT_EQ(CS101_COT_ACTIVATION_TERMINATION, CS101_ASDU_getCOT(sent[7]));
    }

    CS101_ASDU_destroy(request);
    fake_connection_free(&fake);
}

static void test_other_group_is_rejected(void)
{
    FakeConnection fake;
    IMasterConnection connection = fake_connection_init(&fake);
    CS101_ASDU request = create_interrogation(21);

    capture_begin();
    CHECK(interrogation_handler(NULL, connection, request, 21));
    CHECK_STR_EQ("{\"info\":\"received interrogation for group 21\"}\n", capture_end());

    CHECK_INT_EQ(1, fake.sent.count);
    if (fake.sent.count == 1) {
        CHECK_INT_EQ(CS101_COT_ACTIVATION_CON, CS101_ASDU_getCOT(fake.sent.asdus[0]));
        CHECK(CS101_ASDU_isNegative(fake.sent.asdus[0]));
    }

    CS101_ASDU_destroy(request);
    fake_connection_free(&fake);
}

int main(void)
{
    RUN_TEST(test_station_interrogation);
    RUN_TEST(test_other_group_is_rejected);
    return ut_summary();
}

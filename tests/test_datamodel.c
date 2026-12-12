#include "datamodel.h"

#include "unit_test.h"

static void test_init_sets_start_values(void)
{
    datamodel_init();

    SinglePointData sp[NUMBERS_OF_M_SP_TB_1];
    DoublePointData dp[NUMBERS_OF_M_DP_TB_1];
    MeasuredValueData me[NUMBERS_OF_M_ME_TD_1];
    MeasuredValueData mf[NUMBERS_OF_M_ME_TF_1];
    ScaledValueData ms[NUMBERS_OF_M_ME_TE_1];
    struct sBinaryCounterReading it[NUMBERS_OF_M_IT_TB_1];

    datamodel_get_single_points(sp);
    datamodel_get_double_points(dp);
    datamodel_get_measured_values(me);
    datamodel_get_short_floats(mf);
    datamodel_get_scaled_values(ms);
    datamodel_get_integrated_totals(it, 0);

    for (int i = 0; i < NUMBERS_OF_M_SP_TB_1; i++) {
        CHECK(!sp[i].value);
        CHECK_INT_EQ(IEC60870_QUALITY_GOOD, sp[i].quality);
    }
    for (int i = 0; i < NUMBERS_OF_M_DP_TB_1; i++) {
        CHECK_INT_EQ(IEC60870_DOUBLE_POINT_OFF, dp[i].value);
        CHECK_INT_EQ(IEC60870_QUALITY_GOOD, dp[i].quality);
    }
    for (int i = 0; i < NUMBERS_OF_M_ME_TD_1; i++) {
        CHECK_DOUBLE_NEAR(0.0, me[i].value, 0.0);
        CHECK_INT_EQ(IEC60870_QUALITY_GOOD, me[i].quality);
    }
    for (int i = 0; i < NUMBERS_OF_M_ME_TF_1; i++) {
        CHECK_DOUBLE_NEAR(0.0, mf[i].value, 0.0);
        CHECK_INT_EQ(IEC60870_QUALITY_GOOD, mf[i].quality);
    }
    for (int i = 0; i < NUMBERS_OF_M_ME_TE_1; i++) {
        CHECK_INT_EQ(0, ms[i].value);
        CHECK_INT_EQ(IEC60870_QUALITY_GOOD, ms[i].quality);
    }
    for (int i = 0; i < NUMBERS_OF_M_IT_TB_1; i++) {
        CHECK_INT_EQ(0, BinaryCounterReading_getValue(&it[i]));
    }
}

static void test_init_resets_changed_values(void)
{
    datamodel_init();
    datamodel_update_single_point(0, true, IEC60870_QUALITY_INVALID);
    datamodel_update_double_point(0, IEC60870_DOUBLE_POINT_ON, IEC60870_QUALITY_GOOD);
    datamodel_update_measured_value(0, 0.5f, IEC60870_QUALITY_GOOD);
    datamodel_update_short_float(0, 1.5f, IEC60870_QUALITY_GOOD);
    datamodel_update_scaled_value(0, 100, IEC60870_QUALITY_GOOD);
    datamodel_update_integrated_total(0, 42);

    datamodel_init();

    CHECK_INT_EQ(DATAMODEL_UNCHANGED, datamodel_update_short_float(0, 0.0f, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_UNCHANGED, datamodel_update_scaled_value(0, 0, IEC60870_QUALITY_GOOD));

    CHECK_INT_EQ(DATAMODEL_UNCHANGED, datamodel_update_single_point(0, false, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_UNCHANGED,
                 datamodel_update_double_point(0, IEC60870_DOUBLE_POINT_OFF, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_UNCHANGED, datamodel_update_measured_value(0, 0.0f, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_UNCHANGED, datamodel_update_integrated_total(0, 0));
}

static void test_single_point_reports_changes(void)
{
    datamodel_init();
    int last = NUMBERS_OF_M_SP_TB_1 - 1;

    CHECK_INT_EQ(DATAMODEL_CHANGED, datamodel_update_single_point(last, true, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_UNCHANGED, datamodel_update_single_point(last, true, IEC60870_QUALITY_GOOD));
    /* a quality change alone is a change */
    CHECK_INT_EQ(DATAMODEL_CHANGED, datamodel_update_single_point(last, true, IEC60870_QUALITY_INVALID));

    SinglePointData sp[NUMBERS_OF_M_SP_TB_1];
    datamodel_get_single_points(sp);
    CHECK(sp[last].value);
    CHECK_INT_EQ(IEC60870_QUALITY_INVALID, sp[last].quality);
    CHECK(!sp[0].value);
}

static void test_double_point_reports_changes(void)
{
    datamodel_init();

    CHECK_INT_EQ(DATAMODEL_CHANGED, datamodel_update_double_point(2, IEC60870_DOUBLE_POINT_ON, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_UNCHANGED, datamodel_update_double_point(2, IEC60870_DOUBLE_POINT_ON, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_CHANGED, datamodel_update_double_point(2, IEC60870_DOUBLE_POINT_ON, IEC60870_QUALITY_BLOCKED));

    DoublePointData dp[NUMBERS_OF_M_DP_TB_1];
    datamodel_get_double_points(dp);
    CHECK_INT_EQ(IEC60870_DOUBLE_POINT_ON, dp[2].value);
    CHECK_INT_EQ(IEC60870_QUALITY_BLOCKED, dp[2].quality);
}

static void test_measured_value_reports_changes(void)
{
    datamodel_init();

    CHECK_INT_EQ(DATAMODEL_CHANGED, datamodel_update_measured_value(7, 0.25f, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_UNCHANGED, datamodel_update_measured_value(7, 0.25f, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_CHANGED, datamodel_update_measured_value(7, -0.25f, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_CHANGED, datamodel_update_measured_value(7, -0.25f, IEC60870_QUALITY_OVERFLOW));

    MeasuredValueData me[NUMBERS_OF_M_ME_TD_1];
    datamodel_get_measured_values(me);
    CHECK_DOUBLE_NEAR(-0.25, me[7].value, 0.0);
    CHECK_INT_EQ(IEC60870_QUALITY_OVERFLOW, me[7].quality);
}

static void test_short_float_reports_changes(void)
{
    datamodel_init();
    int last = NUMBERS_OF_M_ME_TF_1 - 1;

    CHECK_INT_EQ(DATAMODEL_CHANGED, datamodel_update_short_float(last, 1234.5f, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_UNCHANGED, datamodel_update_short_float(last, 1234.5f, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_CHANGED, datamodel_update_short_float(last, -1234.5f, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_CHANGED, datamodel_update_short_float(last, -1234.5f, IEC60870_QUALITY_INVALID));

    MeasuredValueData mf[NUMBERS_OF_M_ME_TF_1];
    datamodel_get_short_floats(mf);
    CHECK_DOUBLE_NEAR(-1234.5, mf[last].value, 0.0);
    CHECK_INT_EQ(IEC60870_QUALITY_INVALID, mf[last].quality);
}

static void test_scaled_value_reports_changes(void)
{
    datamodel_init();
    int last = NUMBERS_OF_M_ME_TE_1 - 1;

    CHECK_INT_EQ(DATAMODEL_CHANGED, datamodel_update_scaled_value(last, -300, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_UNCHANGED, datamodel_update_scaled_value(last, -300, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_CHANGED, datamodel_update_scaled_value(last, -300, IEC60870_QUALITY_OVERFLOW));

    ScaledValueData ms[NUMBERS_OF_M_ME_TE_1];
    datamodel_get_scaled_values(ms);
    CHECK_INT_EQ(-300, ms[last].value);
    CHECK_INT_EQ(IEC60870_QUALITY_OVERFLOW, ms[last].quality);
}

static void test_integrated_total_reports_changes(void)
{
    datamodel_init();

    CHECK_INT_EQ(DATAMODEL_CHANGED, datamodel_update_integrated_total(1, 1000));
    CHECK_INT_EQ(DATAMODEL_UNCHANGED, datamodel_update_integrated_total(1, 1000));

    struct sBinaryCounterReading it[NUMBERS_OF_M_IT_TB_1];
    datamodel_get_integrated_totals(it, 0);
    CHECK_INT_EQ(0, BinaryCounterReading_getValue(&it[0]));
    CHECK_INT_EQ(1000, BinaryCounterReading_getValue(&it[1]));
}

static void test_integrated_totals_get_sequence_number(void)
{
    datamodel_init();
    datamodel_update_integrated_total(0, 5);

    struct sBinaryCounterReading it[NUMBERS_OF_M_IT_TB_1];
    datamodel_get_integrated_totals(it, 7);
    for (int i = 0; i < NUMBERS_OF_M_IT_TB_1; i++) {
        CHECK_INT_EQ(7, BinaryCounterReading_getSequenceNumber(&it[i]));
    }
    CHECK_INT_EQ(5, BinaryCounterReading_getValue(&it[0]));

    /* the sequence number has 5 bits */
    datamodel_get_integrated_totals(it, 33);
    CHECK_INT_EQ(1, BinaryCounterReading_getSequenceNumber(&it[0]));
}

static void test_invalid_index_is_rejected(void)
{
    datamodel_init();

    CHECK_INT_EQ(DATAMODEL_INVALID_INDEX, datamodel_update_single_point(-1, true, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_INVALID_INDEX,
                 datamodel_update_single_point(NUMBERS_OF_M_SP_TB_1, true, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_INVALID_INDEX,
                 datamodel_update_double_point(-1, IEC60870_DOUBLE_POINT_ON, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_INVALID_INDEX,
                 datamodel_update_double_point(NUMBERS_OF_M_DP_TB_1, IEC60870_DOUBLE_POINT_ON, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_INVALID_INDEX, datamodel_update_measured_value(-1, 1.0f, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_INVALID_INDEX,
                 datamodel_update_measured_value(NUMBERS_OF_M_ME_TD_1, 1.0f, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_INVALID_INDEX, datamodel_update_short_float(-1, 1.0f, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_INVALID_INDEX,
                 datamodel_update_short_float(NUMBERS_OF_M_ME_TF_1, 1.0f, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_INVALID_INDEX, datamodel_update_scaled_value(-1, 1, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_INVALID_INDEX,
                 datamodel_update_scaled_value(NUMBERS_OF_M_ME_TE_1, 1, IEC60870_QUALITY_GOOD));
    CHECK_INT_EQ(DATAMODEL_INVALID_INDEX, datamodel_update_integrated_total(-1, 1));
    CHECK_INT_EQ(DATAMODEL_INVALID_INDEX, datamodel_update_integrated_total(NUMBERS_OF_M_IT_TB_1, 1));
}

int main(void)
{
    RUN_TEST(test_init_sets_start_values);
    RUN_TEST(test_init_resets_changed_values);
    RUN_TEST(test_single_point_reports_changes);
    RUN_TEST(test_double_point_reports_changes);
    RUN_TEST(test_measured_value_reports_changes);
    RUN_TEST(test_short_float_reports_changes);
    RUN_TEST(test_scaled_value_reports_changes);
    RUN_TEST(test_integrated_total_reports_changes);
    RUN_TEST(test_integrated_totals_get_sequence_number);
    RUN_TEST(test_invalid_index_is_rejected);
    return ut_summary();
}

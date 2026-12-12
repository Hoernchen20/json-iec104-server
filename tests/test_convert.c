#include "convert.h"

#include "unit_test.h"

static void test_type_id_of_supported_types(void)
{
    CHECK_INT_EQ(M_SP_TB_1, getTypeIdFromString("M_SP_TB_1"));
    CHECK_INT_EQ(M_DP_TB_1, getTypeIdFromString("M_DP_TB_1"));
    CHECK_INT_EQ(M_ME_TD_1, getTypeIdFromString("M_ME_TD_1"));
    CHECK_INT_EQ(M_ME_TF_1, getTypeIdFromString("M_ME_TF_1"));
    CHECK_INT_EQ(M_ME_TE_1, getTypeIdFromString("M_ME_TE_1"));
    CHECK_INT_EQ(M_IT_TB_1, getTypeIdFromString("M_IT_TB_1"));
}

static void test_type_id_of_unknown_type_is_zero(void)
{
    CHECK_INT_EQ(0, getTypeIdFromString(""));
    CHECK_INT_EQ(0, getTypeIdFromString("typo"));
    CHECK_INT_EQ(0, getTypeIdFromString("m_sp_tb_1"));
    CHECK_INT_EQ(0, getTypeIdFromString("M_SP_TB_1 "));
    CHECK_INT_EQ(0, getTypeIdFromString("command"));
}

static void test_command_string(void)
{
    CHECK(isCommandString("command"));
    CHECK(!isCommandString("Command"));
    CHECK(!isCommandString(""));
    CHECK(!isCommandString("M_SP_TB_1"));
}

static void test_quality_descriptors(void)
{
    CHECK_INT_EQ(IEC60870_QUALITY_GOOD, getQualityDescriptorFromString("IEC60870_QUALITY_GOOD"));
    CHECK_INT_EQ(IEC60870_QUALITY_INVALID, getQualityDescriptorFromString("IEC60870_QUALITY_INVALID"));
    CHECK_INT_EQ(IEC60870_QUALITY_OVERFLOW, getQualityDescriptorFromString("IEC60870_QUALITY_OVERFLOW"));
    CHECK_INT_EQ(IEC60870_QUALITY_RESERVED, getQualityDescriptorFromString("IEC60870_QUALITY_RESERVED"));
    CHECK_INT_EQ(IEC60870_QUALITY_ELAPSED_TIME_INVALID,
                 getQualityDescriptorFromString("IEC60870_QUALITY_ELAPSED_TIME_INVALID"));
    CHECK_INT_EQ(IEC60870_QUALITY_BLOCKED, getQualityDescriptorFromString("IEC60870_QUALITY_BLOCKED"));
    CHECK_INT_EQ(IEC60870_QUALITY_SUBSTITUTED, getQualityDescriptorFromString("IEC60870_QUALITY_SUBSTITUTED"));
    CHECK_INT_EQ(IEC60870_QUALITY_NON_TOPICAL, getQualityDescriptorFromString("IEC60870_QUALITY_NON_TOPICAL"));
}

static void test_unknown_quality_is_good(void)
{
    CHECK_INT_EQ(IEC60870_QUALITY_GOOD, getQualityDescriptorFromString(""));
    CHECK_INT_EQ(IEC60870_QUALITY_GOOD, getQualityDescriptorFromString("INVALID"));
}

int main(void)
{
    RUN_TEST(test_type_id_of_supported_types);
    RUN_TEST(test_type_id_of_unknown_type_is_zero);
    RUN_TEST(test_command_string);
    RUN_TEST(test_quality_descriptors);
    RUN_TEST(test_unknown_quality_is_good);
    return ut_summary();
}

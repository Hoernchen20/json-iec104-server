#include "json_input.h"

#include "test_support.h"
#include "unit_test.h"

static JsonInputResult parse(const char *line, DataMessage *message, const char **output)
{
    capture_begin();
    JsonInputResult result = json_input_parse(line, message);
    *output = capture_end();
    return result;
}

static void test_complete_data_message(void)
{
    DataMessage message;
    const char *output;

    JsonInputResult result = parse(
        "{\"type\":\"M_ME_TD_1\",\"value\":0.12345,\"address\":3,\"qualifier\":\"IEC60870_QUALITY_INVALID\"}\n",
        &message, &output);

    CHECK_INT_EQ(JSON_INPUT_DATA, result);
    CHECK_INT_EQ(M_ME_TD_1, message.type);
    CHECK_DOUBLE_NEAR(0.12345, message.value, 1e-12);
    CHECK_INT_EQ(3, message.address);
    CHECK_INT_EQ(IEC60870_QUALITY_INVALID, message.quality);
    CHECK_STR_EQ("", output);
}

static void test_fields_in_any_order(void)
{
    DataMessage message;
    const char *output;

    JsonInputResult result = parse(
        "{\"qualifier\":\"IEC60870_QUALITY_GOOD\",\"address\":0,\"value\":1,\"type\":\"M_SP_TB_1\"}", &message, &output);

    CHECK_INT_EQ(JSON_INPUT_DATA, result);
    CHECK_INT_EQ(M_SP_TB_1, message.type);
    CHECK_DOUBLE_NEAR(1.0, message.value, 0.0);
}

static void test_unknown_qualifier_is_good(void)
{
    DataMessage message;
    const char *output;

    JsonInputResult result = parse(
        "{\"type\":\"M_SP_TB_1\",\"value\":1,\"address\":0,\"qualifier\":\"whatever\"}", &message, &output);

    CHECK_INT_EQ(JSON_INPUT_DATA, result);
    CHECK_INT_EQ(IEC60870_QUALITY_GOOD, message.quality);
}

static void test_address_is_truncated(void)
{
    DataMessage message;
    const char *output;

    JsonInputResult result = parse(
        "{\"type\":\"M_IT_TB_1\",\"value\":10,\"address\":2.7,\"qualifier\":\"IEC60870_QUALITY_GOOD\"}",
        &message, &output);

    CHECK_INT_EQ(JSON_INPUT_DATA, result);
    CHECK_INT_EQ(2, message.address);
}

static void test_shutdown_command(void)
{
    DataMessage message;
    const char *output;

    CHECK_INT_EQ(JSON_INPUT_SHUTDOWN, parse("{\"type\":\"command\",\"value\":0}", &message, &output));
    CHECK_STR_CONTAINS(output, "invalid data address");
}

static void test_other_command_value_is_ignored(void)
{
    DataMessage message;
    const char *output;

    CHECK_INT_EQ(JSON_INPUT_IGNORED, parse("{\"type\":\"command\",\"value\":1}", &message, &output));
}

static void test_command_without_value_is_no_shutdown(void)
{
    DataMessage message;
    const char *output;

    /* type and address are two valid fields, but the value is missing */
    CHECK_INT_EQ(JSON_INPUT_IGNORED, parse("{\"type\":\"command\",\"address\":0}", &message, &output));
    CHECK_STR_CONTAINS(output, "invalid data value");
}

static void test_command_with_all_fields_is_ignored(void)
{
    DataMessage message;
    const char *output;

    CHECK_INT_EQ(JSON_INPUT_IGNORED,
                 parse("{\"type\":\"command\",\"value\":0,\"address\":0,\"qualifier\":\"IEC60870_QUALITY_GOOD\"}",
                       &message, &output));
}

static void test_unknown_type_is_no_command(void)
{
    DataMessage message;
    const char *output;

    CHECK_INT_EQ(JSON_INPUT_INVALID, parse("{\"type\":\"typo\",\"value\":0}", &message, &output));
    CHECK_STR_CONTAINS(output, "{\"error\":\"unknown data type\"}");
    CHECK_STR_CONTAINS(output, "{\"error\":\"json incomplete\"}");
}

static void test_type_must_be_string(void)
{
    DataMessage message;
    const char *output;

    JsonInputResult result = parse(
        "{\"type\":1,\"value\":1,\"address\":0,\"qualifier\":\"IEC60870_QUALITY_GOOD\"}", &message, &output);

    CHECK_INT_EQ(JSON_INPUT_INVALID, result);
    CHECK_STR_CONTAINS(output, "{\"error\":\"invalid data type\"}");
}

static void test_value_must_be_number(void)
{
    DataMessage message;
    const char *output;

    JsonInputResult result = parse(
        "{\"type\":\"M_SP_TB_1\",\"value\":\"1\",\"address\":0,\"qualifier\":\"IEC60870_QUALITY_GOOD\"}",
        &message, &output);

    CHECK_INT_EQ(JSON_INPUT_INVALID, result);
    CHECK_STR_CONTAINS(output, "{\"error\":\"invalid data value\"}");
}

static void test_missing_qualifier(void)
{
    DataMessage message;
    const char *output;

    JsonInputResult result = parse("{\"type\":\"M_SP_TB_1\",\"value\":1,\"address\":0}", &message, &output);

    CHECK_INT_EQ(JSON_INPUT_INVALID, result);
    CHECK_STR_EQ("{\"error\":\"invalid data qualifier\"}\n{\"error\":\"json incomplete\"}\n", output);
}

static void test_data_type_with_value_only_is_ignored(void)
{
    DataMessage message;
    const char *output;

    CHECK_INT_EQ(JSON_INPUT_IGNORED, parse("{\"type\":\"M_SP_TB_1\",\"value\":1}", &message, &output));
}

static void test_invalid_json(void)
{
    DataMessage message;
    const char *output;

    CHECK_INT_EQ(JSON_INPUT_INVALID, parse("{\"type\":", &message, &output));
    CHECK_STR_EQ("{\"error\":\"invalid json input\"}\n{\"error\":\"json incomplete\"}\n", output);

    CHECK_INT_EQ(JSON_INPUT_INVALID, parse("", &message, &output));
    CHECK_STR_CONTAINS(output, "invalid json input");
}

int main(void)
{
    RUN_TEST(test_complete_data_message);
    RUN_TEST(test_fields_in_any_order);
    RUN_TEST(test_unknown_qualifier_is_good);
    RUN_TEST(test_address_is_truncated);
    RUN_TEST(test_shutdown_command);
    RUN_TEST(test_other_command_value_is_ignored);
    RUN_TEST(test_command_without_value_is_no_shutdown);
    RUN_TEST(test_command_with_all_fields_is_ignored);
    RUN_TEST(test_unknown_type_is_no_command);
    RUN_TEST(test_type_must_be_string);
    RUN_TEST(test_value_must_be_number);
    RUN_TEST(test_missing_qualifier);
    RUN_TEST(test_data_type_with_value_only_is_ignored);
    RUN_TEST(test_invalid_json);
    return ut_summary();
}

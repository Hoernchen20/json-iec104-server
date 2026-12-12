#include "commands.h"
#include "server_config.h"

#include "test_support.h"
#include "unit_test.h"

static CS101_ASDU create_asdu(CS101_CauseOfTransmission cot, InformationObject io)
{
    CS101_ASDU asdu = CS101_ASDU_create(test_parameters(), false, cot, 0, ASDU, false, false);
    CS101_ASDU_addInformationObject(asdu, io);
    InformationObject_destroy(io);
    return asdu;
}

static CS101_ASDU single_command(CS101_CauseOfTransmission cot, int ioa, bool state, int qu)
{
    return create_asdu(cot, (InformationObject) SingleCommand_create(NULL, ioa, state, false, qu));
}

/* Run the handler and return the output; fake.sent holds the replies. */
static const char *handle(FakeConnection *fake, CS101_ASDU asdu)
{
    IMasterConnection connection = fake_connection_init(fake);

    capture_begin();
    CHECK(commands_asdu_handler(NULL, connection, asdu));
    const char *output = capture_end();

    CS101_ASDU_destroy(asdu);
    return output;
}

static void check_confirmed(FakeConnection *fake)
{
    CHECK_INT_EQ(2, fake->sent.count);
    if (fake->sent.count == 2) {
        CHECK_INT_EQ(CS101_COT_ACTIVATION_CON, CS101_ASDU_getCOT(fake->sent.asdus[0]));
        CHECK_INT_EQ(CS101_COT_ACTIVATION_TERMINATION, CS101_ASDU_getCOT(fake->sent.asdus[1]));
    }
}

static void check_single_reply(FakeConnection *fake, CS101_CauseOfTransmission cot)
{
    CHECK_INT_EQ(1, fake->sent.count);
    if (fake->sent.count == 1) {
        CHECK_INT_EQ(cot, CS101_ASDU_getCOT(fake->sent.asdus[0]));
    }
}

static void test_single_command(void)
{
    FakeConnection fake;

    const char *output = handle(&fake, single_command(CS101_COT_ACTIVATION, BASE_ADDRESS_C_SC_NA_1 + 5, true, 0));

    CHECK_STR_EQ("{\"type\":\"C_SC_NA_1\",\"address\":5,\"value\":1,\"qualifier\":0}\n", output);
    check_confirmed(&fake);
    fake_connection_free(&fake);
}

static void test_double_command(void)
{
    FakeConnection fake;
    CS101_ASDU asdu = create_asdu(CS101_COT_ACTIVATION, (InformationObject) DoubleCommand_create(
        NULL, BASE_ADDRESS_C_DC_NA_1 + NUMBERS_OF_C_DC_NA_1 - 1, IEC60870_DOUBLE_POINT_ON, false, 1));

    const char *output = handle(&fake, asdu);

    CHECK_STR_EQ("{\"type\":\"C_DC_NA_1\",\"address\":2047,\"value\":2,\"qualifier\":1}\n", output);
    check_confirmed(&fake);
    fake_connection_free(&fake);
}

static void test_setpoint_command(void)
{
    FakeConnection fake;
    CS101_ASDU asdu = create_asdu(CS101_COT_ACTIVATION, (InformationObject) SetpointCommandNormalized_create(
        NULL, BASE_ADDRESS_C_SE_NA_1, 0.5f, false, 0));

    const char *output = handle(&fake, asdu);

    CHECK_STR_CONTAINS(output, "{\"type\":\"C_SE_NA_1\",\"address\":0,\"value\":0.5");
    CHECK_STR_CONTAINS(output, ",\"qualifier\":0}\n");
    check_confirmed(&fake);
    fake_connection_free(&fake);
}

static void test_address_out_of_range(void)
{
    FakeConnection fake;

    const char *output = handle(&fake, single_command(CS101_COT_ACTIVATION, BASE_ADDRESS_C_SC_NA_1 - 1, true, 0));
    CHECK_STR_EQ("{\"warn\":\"received address not in range: 24576\"}\n", output);
    check_single_reply(&fake, CS101_COT_UNKNOWN_IOA);
    fake_connection_free(&fake);

    output = handle(&fake, single_command(CS101_COT_ACTIVATION, BASE_ADDRESS_C_SC_NA_1 + NUMBERS_OF_C_SC_NA_1, true, 0));
    CHECK_STR_CONTAINS(output, "received address not in range");
    check_single_reply(&fake, CS101_COT_UNKNOWN_IOA);
    fake_connection_free(&fake);
}

static void test_unknown_type(void)
{
    FakeConnection fake;
    CS101_ASDU asdu = create_asdu(CS101_COT_ACTIVATION, (InformationObject) StepCommand_create(
        NULL, 100, IEC60870_STEP_HIGHER, false, 0));

    const char *output = handle(&fake, asdu);

    CHECK_STR_EQ("{\"warn\":\"received unknown type id: 47\"}\n", output);
    check_single_reply(&fake, CS101_COT_UNKNOWN_TYPE_ID);
    fake_connection_free(&fake);
}

static void test_wrong_cause_of_transmission(void)
{
    FakeConnection fake;

    const char *output = handle(&fake, single_command(CS101_COT_DEACTIVATION, BASE_ADDRESS_C_SC_NA_1, true, 0));

    CHECK_STR_EQ("", output);
    check_single_reply(&fake, CS101_COT_UNKNOWN_COT);
    fake_connection_free(&fake);
}

int main(void)
{
    RUN_TEST(test_single_command);
    RUN_TEST(test_double_command);
    RUN_TEST(test_setpoint_command);
    RUN_TEST(test_address_out_of_range);
    RUN_TEST(test_unknown_type);
    RUN_TEST(test_wrong_cause_of_transmission);
    return ut_summary();
}

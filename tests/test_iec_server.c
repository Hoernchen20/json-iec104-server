#include "iec_server.h"

#include "unit_test.h"

static void test_create_server(void)
{
    CS104_Slave slave = iec_server_create();

    CHECK(slave != NULL);
    CHECK(!CS104_Slave_isRunning(slave));
    CHECK_INT_EQ(0, CS104_Slave_getOpenConnections(slave));

    CS104_Slave_destroy(slave);
}

int main(void)
{
    RUN_TEST(test_create_server);
    return ut_summary();
}

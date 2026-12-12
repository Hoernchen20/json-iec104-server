#include "connection.h"
#include "server_config.h"

#include "test_support.h"
#include "unit_test.h"

static void test_configured_clients_are_accepted(void)
{
    capture_begin();
    CHECK(connection_request_handler(NULL, IP_ADDRESS_FER_1));
    CHECK(connection_request_handler(NULL, IP_ADDRESS_FER_2));
    CHECK_STR_EQ("{\"info\":\"accept connection from " IP_ADDRESS_FER_1 "\"}\n"
                 "{\"info\":\"accept connection from " IP_ADDRESS_FER_2 "\"}\n",
                 capture_end());
}

static void test_other_clients_are_denied(void)
{
    capture_begin();
    CHECK(!connection_request_handler(NULL, "192.168.1.1"));
    CHECK(!connection_request_handler(NULL, ""));
    CHECK_STR_EQ("{\"warn\":\"deny connection from 192.168.1.1\"}\n"
                 "{\"warn\":\"deny connection from \"}\n",
                 capture_end());
}

static void test_events(void)
{
    capture_begin();
    connection_event_handler(NULL, NULL, CS104_CON_EVENT_CONNECTION_OPENED);
    connection_event_handler(NULL, NULL, CS104_CON_EVENT_ACTIVATED);
    connection_event_handler(NULL, NULL, CS104_CON_EVENT_DEACTIVATED);
    connection_event_handler(NULL, NULL, CS104_CON_EVENT_CONNECTION_CLOSED);
    CHECK_STR_EQ("{\"info\":\"received STARTDT_CON\"}\n{\"info\":\"received STOPDT_CON\"}\n", capture_end());
}

int main(void)
{
    RUN_TEST(test_configured_clients_are_accepted);
    RUN_TEST(test_other_clients_are_denied);
    RUN_TEST(test_events);
    return ut_summary();
}

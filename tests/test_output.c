#include "output.h"

#include "test_support.h"
#include "unit_test.h"

static void test_line_appends_newline(void)
{
    capture_begin();
    output_line("{\"type\":\"%s\",\"value\":%d}", "C_SC_NA_1", 1);
    CHECK_STR_EQ("{\"type\":\"C_SC_NA_1\",\"value\":1}\n", capture_end());
}

static void test_message_levels(void)
{
    capture_begin();
    output_info("server start %s", "successed");
    output_warn("deny connection from %s", "1.2.3.4");
    output_error("address not in range");
    CHECK_STR_EQ("{\"info\":\"server start successed\"}\n"
                 "{\"warn\":\"deny connection from 1.2.3.4\"}\n"
                 "{\"error\":\"address not in range\"}\n",
                 capture_end());
}

int main(void)
{
    RUN_TEST(test_line_appends_newline);
    RUN_TEST(test_message_levels);
    return ut_summary();
}

#include "datamodel.h"
#include "integrated_totals.h"

#include "test_support.h"
#include "unit_test.h"

static void test_due_in_second_one(void)
{
    struct tm local_time = {0};

    local_time.tm_sec = 1;
    CHECK(integrated_totals_is_due(&local_time));

    local_time.tm_sec = 0;
    CHECK(!integrated_totals_is_due(&local_time));
    local_time.tm_sec = 2;
    CHECK(!integrated_totals_is_due(&local_time));
    local_time.tm_sec = 59;
    CHECK(!integrated_totals_is_due(&local_time));
}

static void test_send_all_counters(void)
{
    datamodel_init();
    datamodel_update_integrated_total(0, 123);
    datamodel_update_integrated_total(1, 456);

    AsduRecorder recorder;
    recorder_init(&recorder);

    integrated_totals_send(test_parameters(), 3, recorder_sink, &recorder);

    CHECK_INT_EQ(1, recorder.count);
    if (recorder.count == 1) {
        CS101_ASDU asdu = recorder.asdus[0];
        CHECK_INT_EQ(M_IT_NA_1, CS101_ASDU_getTypeID(asdu));
        CHECK_INT_EQ(CS101_COT_SPONTANEOUS, CS101_ASDU_getCOT(asdu));
        CHECK_INT_EQ(ASDU, CS101_ASDU_getCA(asdu));
        CHECK_INT_EQ(NUMBERS_OF_M_IT_TB_1, CS101_ASDU_getNumberOfElements(asdu));

        int expected[] = { 123, 456 };
        for (int i = 0; i < NUMBERS_OF_M_IT_TB_1; i++) {
            IntegratedTotals io = (IntegratedTotals) CS101_ASDU_getElement(asdu, i);
            BinaryCounterReading bcr = IntegratedTotals_getBCR(io);
            CHECK_INT_EQ(BASE_ADDRESS_M_IT_NA_1 + i, InformationObject_getObjectAddress((InformationObject) io));
            CHECK_INT_EQ(expected[i], BinaryCounterReading_getValue(bcr));
            CHECK_INT_EQ(3, BinaryCounterReading_getSequenceNumber(bcr));
            InformationObject_destroy((InformationObject) io);
        }
    }

    recorder_free(&recorder);
}

static void test_thread_stops_when_not_running(void)
{
    CS104_Slave slave = CS104_Slave_create(10, 10);
    atomic_bool running = true;
    IntegratedTotalsTask task;

    CHECK(integrated_totals_start(&task, slave, &running));
    running = false;
    integrated_totals_join(&task);
    CHECK(!task.started);

    /* joining again does nothing */
    integrated_totals_join(&task);

    CS104_Slave_destroy(slave);
}

int main(void)
{
    RUN_TEST(test_due_in_second_one);
    RUN_TEST(test_send_all_counters);
    RUN_TEST(test_thread_stops_when_not_running);
    return ut_summary();
}

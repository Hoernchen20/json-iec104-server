#include "asdu_batch.h"

#include "test_support.h"
#include "unit_test.h"

/* (249 bytes - 6 bytes header) / (3 bytes IOA + 1 byte SIQ) */
#define SINGLE_POINTS_PER_ASDU (60)

static void add_single_points(AsduBatch *batch, int count)
{
    SinglePointInformation io = SinglePointInformation_create(NULL, 0, false, 0);
    for (int i = 0; i < count; i++) {
        SinglePointInformation_create(io, 100 + i, i % 2, IEC60870_QUALITY_GOOD);
        CHECK(asdu_batch_add(batch, (InformationObject) io));
    }
    InformationObject_destroy((InformationObject) io);
}

static void test_empty_batch_sends_nothing(void)
{
    AsduRecorder recorder;
    recorder_init(&recorder);
    AsduBatch batch;

    CHECK(asdu_batch_begin(&batch, test_parameters(), CS101_COT_SPONTANEOUS, recorder_sink, &recorder));
    asdu_batch_end(&batch);

    CHECK_INT_EQ(0, recorder.count);
}

static void test_small_batch_is_one_asdu(void)
{
    AsduRecorder recorder;
    recorder_init(&recorder);
    AsduBatch batch;

    asdu_batch_begin(&batch, test_parameters(), CS101_COT_INTERROGATED_BY_STATION, recorder_sink, &recorder);
    add_single_points(&batch, 3);
    asdu_batch_end(&batch);

    CHECK_INT_EQ(1, recorder.count);
    CS101_ASDU asdu = recorder.asdus[0];
    CHECK_INT_EQ(M_SP_NA_1, CS101_ASDU_getTypeID(asdu));
    CHECK_INT_EQ(CS101_COT_INTERROGATED_BY_STATION, CS101_ASDU_getCOT(asdu));
    CHECK_INT_EQ(ASDU, CS101_ASDU_getCA(asdu));
    CHECK_INT_EQ(3, CS101_ASDU_getNumberOfElements(asdu));

    recorder_free(&recorder);
}

static void test_full_asdu_starts_a_new_one(void)
{
    AsduRecorder recorder;
    recorder_init(&recorder);
    AsduBatch batch;

    asdu_batch_begin(&batch, test_parameters(), CS101_COT_SPONTANEOUS, recorder_sink, &recorder);
    add_single_points(&batch, SINGLE_POINTS_PER_ASDU + 5);
    asdu_batch_end(&batch);

    CHECK_INT_EQ(2, recorder.count);
    CHECK_INT_EQ(SINGLE_POINTS_PER_ASDU, CS101_ASDU_getNumberOfElements(recorder.asdus[0]));
    CHECK_INT_EQ(5, CS101_ASDU_getNumberOfElements(recorder.asdus[1]));

    /* no object is lost or duplicated */
    InformationObject first = CS101_ASDU_getElement(recorder.asdus[1], 0);
    CHECK_INT_EQ(100 + SINGLE_POINTS_PER_ASDU, InformationObject_getObjectAddress(first));
    InformationObject_destroy(first);

    recorder_free(&recorder);
}

int main(void)
{
    RUN_TEST(test_empty_batch_sends_nothing);
    RUN_TEST(test_small_batch_is_one_asdu);
    RUN_TEST(test_full_asdu_starts_a_new_one);
    return ut_summary();
}

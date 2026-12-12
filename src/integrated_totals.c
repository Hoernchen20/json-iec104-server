#include "hal_thread.h"

#include "cp56time.h"
#include "datamodel.h"

#include "integrated_totals.h"

#define SEND_AT_SECOND   (1)
#define CHECK_INTERVAL_MS (1000)

bool integrated_totals_is_due(const struct tm *local_time)
{
    return local_time->tm_sec == SEND_AT_SECOND;
}

void integrated_totals_send(CS101_AppLayerParameters parameters, int sequence_number, const CP56Time2a time,
                            AsduSink sink, void *context)
{
    struct sBinaryCounterReading counters[NUMBERS_OF_M_IT_TB_1];
    datamodel_get_integrated_totals(counters, sequence_number);

    AsduBatch batch;
    asdu_batch_begin(&batch, parameters, CS101_COT_SPONTANEOUS, sink, context);
    IntegratedTotalsWithCP56Time2a io = IntegratedTotalsWithCP56Time2a_create(NULL, 0, &counters[0], time);
    for (int i = 0; i < NUMBERS_OF_M_IT_TB_1; i++) {
        IntegratedTotalsWithCP56Time2a_create(io, BASE_ADDRESS_M_IT_TB_1 + i, &counters[i], time);
        asdu_batch_add(&batch, (InformationObject) io);
    }
    InformationObject_destroy((InformationObject) io);
    asdu_batch_end(&batch);
}

static void enqueue_to_slave(void *context, CS101_ASDU asdu)
{
    CS104_Slave_enqueueASDU((CS104_Slave) context, asdu);
}

static void *integrated_totals_thread(void *arg)
{
    IntegratedTotalsTask *task = arg;
    int sequence_number = 0;

    while (*task->running) {
        time_t now = time(NULL);
        struct tm local_time;
        localtime_r(&now, &local_time);

        if (integrated_totals_is_due(&local_time) && CS104_Slave_getOpenConnections(task->slave) > 0) {
            struct sCP56Time2a time;
            cp56time_set_now(&time);
            integrated_totals_send(CS104_Slave_getAppLayerParameters(task->slave), sequence_number, &time,
                                   enqueue_to_slave, task->slave);
            sequence_number++;
        }
        Thread_sleep(CHECK_INTERVAL_MS);
    }

    return NULL;
}

bool integrated_totals_start(IntegratedTotalsTask *task, CS104_Slave slave, atomic_bool *running)
{
    task->slave = slave;
    task->running = running;
    task->started = pthread_create(&task->thread, NULL, integrated_totals_thread, task) == 0;

    return task->started;
}

void integrated_totals_join(IntegratedTotalsTask *task)
{
    if (task->started) {
        pthread_join(task->thread, NULL);
        task->started = false;
    }
}

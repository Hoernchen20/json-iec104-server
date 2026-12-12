#ifndef INTEGRATED_TOTALS_H_
#define INTEGRATED_TOTALS_H_

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <time.h>

#include "cs104_slave.h"

#include "asdu_batch.h"

/* Background thread that sends all integrated totals once per minute. */
typedef struct {
    CS104_Slave slave;
    atomic_bool *running; /* the thread stops when this becomes false */
    pthread_t thread;
    bool started;
} IntegratedTotalsTask;

bool integrated_totals_start(IntegratedTotalsTask *task, CS104_Slave slave, atomic_bool *running);

/* Wait until the thread has stopped. Does nothing if it was not started. */
void integrated_totals_join(IntegratedTotalsTask *task);

/* True in the second of each minute in which the totals are sent. */
bool integrated_totals_is_due(const struct tm *local_time);

/* Pass all integrated totals (M_IT_TB_1) with the sequence number and time tag to sink. */
void integrated_totals_send(CS101_AppLayerParameters parameters, int sequence_number, const CP56Time2a time,
                            AsduSink sink, void *context);

#endif /* INTEGRATED_TOTALS_H_ */

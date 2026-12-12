#ifndef ASDU_BATCH_H_
#define ASDU_BATCH_H_

#include <stdbool.h>

#include "iec60870_common.h"

#include "server_config.h"

/* Receives every complete ASDU of a batch. The ASDU is destroyed afterwards. */
typedef void (*AsduSink)(void *context, CS101_ASDU asdu);

/*
 * Collects information objects of one type into ASDUs. When an ASDU is full,
 * it is passed to the sink and a new one is started, so any number of
 * objects can be sent.
 */
typedef struct {
    CS101_ASDU asdu;
    AsduSink sink;
    void *context;
} AsduBatch;

bool asdu_batch_begin(AsduBatch *batch, CS101_AppLayerParameters parameters, CS101_CauseOfTransmission cot,
                      AsduSink sink, void *context);

/* The information object is copied; the caller keeps ownership. */
bool asdu_batch_add(AsduBatch *batch, InformationObject io);

/* Pass the last ASDU to the sink (if it is not empty) and free the batch. */
void asdu_batch_end(AsduBatch *batch);

#endif /* ASDU_BATCH_H_ */

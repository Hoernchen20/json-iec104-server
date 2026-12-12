#include <stddef.h>

#include "asdu_batch.h"

bool asdu_batch_begin(AsduBatch *batch, CS101_AppLayerParameters parameters, CS101_CauseOfTransmission cot,
                      AsduSink sink, void *context)
{
    batch->asdu = CS101_ASDU_create(parameters, false, cot, ASDU, ASDU, false, false);
    batch->sink = sink;
    batch->context = context;

    return batch->asdu != NULL;
}

static void flush(AsduBatch *batch)
{
    if (CS101_ASDU_getNumberOfElements(batch->asdu) > 0) {
        batch->sink(batch->context, batch->asdu);
        CS101_ASDU_removeAllElements(batch->asdu);
    }
}

bool asdu_batch_add(AsduBatch *batch, InformationObject io)
{
    if (CS101_ASDU_addInformationObject(batch->asdu, io)) {
        return true;
    }

    /* ASDU is full: send it and retry with an empty one */
    flush(batch);
    return CS101_ASDU_addInformationObject(batch->asdu, io);
}

void asdu_batch_end(AsduBatch *batch)
{
    flush(batch);
    CS101_ASDU_destroy(batch->asdu);
    batch->asdu = NULL;
}

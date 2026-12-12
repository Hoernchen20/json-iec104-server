#ifndef TEST_SUPPORT_H_
#define TEST_SUPPORT_H_

#include <stdbool.h>

#include "iec60870_slave.h"

/* --- Output capture ----------------------------------------------------- */

/* Redirect everything written with output_*() into a buffer. */
void capture_begin(void);

/* Stop capturing and return the captured text (valid until the next capture_begin()). */
const char *capture_end(void);

/* --- ASDU recording ------------------------------------------------------- */

#define RECORDER_MAX_ASDUS (16)

/* Keeps a copy of every ASDU it receives, e.g. as AsduSink. */
typedef struct {
    CS101_ASDU asdus[RECORDER_MAX_ASDUS];
    int count;
} AsduRecorder;

void recorder_init(AsduRecorder *recorder);
void recorder_free(AsduRecorder *recorder);
void recorder_sink(void *context, CS101_ASDU asdu); /* context is the AsduRecorder */

/* Default IEC 104 application layer parameters. */
CS101_AppLayerParameters test_parameters(void);

/* --- Fake master connection ------------------------------------------------ */

/* An IMasterConnection that records all ASDUs sent to the master. */
typedef struct {
    struct sIPeerConnection base;
    AsduRecorder sent;
} FakeConnection;

IMasterConnection fake_connection_init(FakeConnection *fake);
void fake_connection_free(FakeConnection *fake);

#endif /* TEST_SUPPORT_H_ */

#include <stdio.h>
#include <stdlib.h>

#include "output.h"

#include "test_support.h"

static FILE *capture_stream = NULL;
static char *capture_buffer = NULL;
static size_t capture_size = 0;

void capture_begin(void)
{
    free(capture_buffer);
    capture_buffer = NULL;
    capture_size = 0;
    capture_stream = open_memstream(&capture_buffer, &capture_size);
    output_set_stream(capture_stream);
}

const char *capture_end(void)
{
    output_set_stream(NULL);
    fclose(capture_stream);
    capture_stream = NULL;
    return capture_buffer;
}

void recorder_init(AsduRecorder *recorder)
{
    recorder->count = 0;
}

void recorder_free(AsduRecorder *recorder)
{
    for (int i = 0; i < recorder->count; i++) {
        CS101_ASDU_destroy(recorder->asdus[i]);
    }
    recorder->count = 0;
}

void recorder_sink(void *context, CS101_ASDU asdu)
{
    AsduRecorder *recorder = context;

    if (recorder->count < RECORDER_MAX_ASDUS) {
        recorder->asdus[recorder->count++] = CS101_ASDU_clone(asdu, NULL);
    } else {
        fprintf(stderr, "recorder full\n");
        abort();
    }
}

CS101_AppLayerParameters test_parameters(void)
{
    static struct sCS101_AppLayerParameters parameters = {
        .sizeOfTypeId = 1,
        .sizeOfVSQ = 1,
        .sizeOfCOT = 2,
        .originatorAddress = 0,
        .sizeOfCA = 2,
        .sizeOfIOA = 3,
        .maxSizeOfASDU = 249,
    };
    return &parameters;
}

static FakeConnection *fake_of(IPeerConnection self)
{
    return self->object;
}

static bool fake_send_asdu(IPeerConnection self, CS101_ASDU asdu)
{
    recorder_sink(&fake_of(self)->sent, asdu);
    return true;
}

static bool fake_send_asdu_ex(IPeerConnection self, CS101_ASDU asdu, bool bypass_queue)
{
    return fake_send_asdu(self, asdu);
}

/* same behaviour as the CS104 slave implementation */
static bool fake_send_act_con(IPeerConnection self, CS101_ASDU asdu, bool negative)
{
    CS101_ASDU_setCOT(asdu, CS101_COT_ACTIVATION_CON);
    CS101_ASDU_setNegative(asdu, negative);
    return fake_send_asdu(self, asdu);
}

static bool fake_send_act_term(IPeerConnection self, CS101_ASDU asdu)
{
    CS101_ASDU_setCOT(asdu, CS101_COT_ACTIVATION_TERMINATION);
    CS101_ASDU_setNegative(asdu, false);
    return fake_send_asdu(self, asdu);
}

static bool fake_is_ready(IPeerConnection self)
{
    return true;
}

static CS101_AppLayerParameters fake_get_parameters(IPeerConnection self)
{
    return test_parameters();
}

IMasterConnection fake_connection_init(FakeConnection *fake)
{
    fake->base = (struct sIPeerConnection) {
        .isReady = fake_is_ready,
        .sendASDU = fake_send_asdu,
        .sendASDUEx = fake_send_asdu_ex,
        .sendACT_CON = fake_send_act_con,
        .sendACT_TERM = fake_send_act_term,
        .close = NULL,
        .getPeerAddress = NULL,
        .getApplicationLayerParameters = fake_get_parameters,
        .object = fake,
    };
    recorder_init(&fake->sent);
    return &fake->base;
}

void fake_connection_free(FakeConnection *fake)
{
    recorder_free(&fake->sent);
}

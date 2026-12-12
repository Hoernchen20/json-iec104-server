#ifndef CP56TIME_H_
#define CP56TIME_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "iec60870_common.h"

/* Set time to the local time (incl. summer time flag) of a UTC timestamp in ms. */
void cp56time_set_local(CP56Time2a time, uint64_t timestamp_ms);

/* Set time to the current local time. */
void cp56time_set_now(CP56Time2a time);

/*
 * Write time as local ISO 8601 string ("%FT%X%z", e.g. 2024-06-01T12:30:00+0200).
 * Returns false if the buffer is too small.
 */
bool cp56time_format(const CP56Time2a time, char *buffer, size_t size);

#endif /* CP56TIME_H_ */

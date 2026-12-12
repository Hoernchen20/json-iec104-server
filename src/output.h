#ifndef OUTPUT_H_
#define OUTPUT_H_

#include <stdio.h>

/*
 * All JSON lines for the consumer on stdout (e.g. Node-RED) go through these
 * functions. Each call writes one complete line, also when called from
 * several threads.
 */

/* Redirect the output, e.g. to a memory stream in tests. NULL restores stdout. */
void output_set_stream(FILE *stream);

/* Write one line; the newline is appended. */
void output_line(const char *format, ...) __attribute__((format(printf, 1, 2)));

/* Write {"<level>":"<message>"}. The message is not escaped. */
void output_message(const char *level, const char *format, ...) __attribute__((format(printf, 2, 3)));

#define output_info(...)  output_message("info", __VA_ARGS__)
#define output_warn(...)  output_message("warn", __VA_ARGS__)
#define output_error(...) output_message("error", __VA_ARGS__)

#endif /* OUTPUT_H_ */

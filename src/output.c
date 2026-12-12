#include <stdarg.h>
#include "output.h"

static FILE *output_stream = NULL;

static FILE *get_stream(void)
{
    return output_stream != NULL ? output_stream : stdout;
}

void output_set_stream(FILE *stream)
{
    output_stream = stream;
}

void output_line(const char *format, ...)
{
    FILE *stream = get_stream();
    va_list args;

    flockfile(stream);
    va_start(args, format);
    vfprintf(stream, format, args);
    va_end(args);
    fputc('\n', stream);
    funlockfile(stream);
}

void output_message(const char *level, const char *format, ...)
{
    FILE *stream = get_stream();
    va_list args;

    flockfile(stream);
    fprintf(stream, "{\"%s\":\"", level);
    va_start(args, format);
    vfprintf(stream, format, args);
    va_end(args);
    fputs("\"}\n", stream);
    funlockfile(stream);
}

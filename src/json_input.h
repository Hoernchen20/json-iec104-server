#ifndef JSON_INPUT_H_
#define JSON_INPUT_H_

#include "iec60870_common.h"

/* A monitoring direction value received on stdin. */
typedef struct {
    IEC60870_5_TypeID type;
    double value;
    int address;              /* index relative to the base address of the type */
    QualityDescriptor quality;
} DataMessage;

typedef enum {
    JSON_INPUT_DATA,     /* message holds a complete data message */
    JSON_INPUT_SHUTDOWN, /* {"type":"command","value":0} */
    JSON_INPUT_IGNORED,  /* nothing to do */
    JSON_INPUT_INVALID   /* the error is already written to the output */
} JsonInputResult;

/*
 * Parse one input line, e.g.
 * {"type":"M_SP_TB_1","value":1,"address":0,"qualifier":"IEC60870_QUALITY_GOOD"}
 * Every missing or invalid field is reported on the output.
 * message is only valid if JSON_INPUT_DATA is returned.
 */
JsonInputResult json_input_parse(const char *line, DataMessage *message);

#endif /* JSON_INPUT_H_ */

#include <math.h>
#include <stdbool.h>

#include "cJSON.h"

#include "convert.h"
#include "output.h"

#include "json_input.h"

#define FIELDS_OF_DATA_MESSAGE    (4) /* type, value, address, qualifier */
#define FIELDS_OF_COMMAND_MESSAGE (2) /* type, value */
#define COMMAND_SHUTDOWN          (0)

typedef struct {
    int valid_fields;
    bool is_command;
    DataMessage data;
} ParsedFields;

static void parse_type(const cJSON *json, ParsedFields *fields)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(json, "type");

    if (!cJSON_IsString(item) || item->valuestring == NULL) {
        output_error("invalid data type");
        return;
    }

    if (isCommandString(item->valuestring)) {
        fields->is_command = true;
        fields->valid_fields++;
    } else if ((fields->data.type = getTypeIdFromString(item->valuestring)) != 0) {
        fields->valid_fields++;
    } else {
        output_error("unknown data type");
    }
}

static void parse_value(const cJSON *json, ParsedFields *fields)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(json, "value");

    if (cJSON_IsNumber(item)) {
        fields->data.value = item->valuedouble;
        fields->valid_fields++;
    } else {
        output_error("invalid data value");
    }
}

static void parse_address(const cJSON *json, ParsedFields *fields)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(json, "address");

    if (cJSON_IsNumber(item)) {
        fields->data.address = (int)item->valuedouble;
        fields->valid_fields++;
    } else {
        output_error("invalid data address");
    }
}

static void parse_qualifier(const cJSON *json, ParsedFields *fields)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(json, "qualifier");

    if (cJSON_IsString(item) && item->valuestring != NULL) {
        fields->data.quality = getQualityDescriptorFromString(item->valuestring);
        fields->valid_fields++;
    } else {
        output_error("invalid data qualifier");
    }
}

static JsonInputResult classify(const ParsedFields *fields)
{
    if (fields->valid_fields >= FIELDS_OF_DATA_MESSAGE) {
        /* a command with address and qualifier is not a data message */
        return fields->is_command ? JSON_INPUT_IGNORED : JSON_INPUT_DATA;
    }

    if (fields->valid_fields == FIELDS_OF_COMMAND_MESSAGE) {
        if (fields->is_command && fields->data.value == COMMAND_SHUTDOWN) {
            return JSON_INPUT_SHUTDOWN;
        }
        return JSON_INPUT_IGNORED;
    }

    output_error("json incomplete");
    return JSON_INPUT_INVALID;
}

JsonInputResult json_input_parse(const char *line, DataMessage *message)
{
    /* sentinels must never match a valid value, e.g. a missing value is not "0" */
    ParsedFields fields = {
        .valid_fields = 0,
        .is_command = false,
        .data = { .type = 0, .value = NAN, .address = -1, .quality = IEC60870_QUALITY_GOOD },
    };

    cJSON *json = cJSON_Parse(line);
    if (json != NULL) {
        parse_type(json, &fields);
        parse_value(json, &fields);
        parse_address(json, &fields);
        parse_qualifier(json, &fields);
        cJSON_Delete(json);
    } else {
        output_error("invalid json input");
    }

    JsonInputResult result = classify(&fields);
    if (result == JSON_INPUT_DATA) {
        *message = fields.data;
    }

    return result;
}

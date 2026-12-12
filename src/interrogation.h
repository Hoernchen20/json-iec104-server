#ifndef INTERROGATION_H_
#define INTERROGATION_H_

#include <stdbool.h>
#include <stdint.h>

#include "iec60870_slave.h"

/* Group of the station interrogation; other groups are rejected. */
#define QOI_STATION_INTERROGATION (20)

/*
 * Handler for the interrogation command (C_IC_NA_1). Answers a station
 * interrogation with all single points, double points and measured values
 * of the data model (without time tag, as required by the standard).
 */
bool interrogation_handler(void *parameter, IMasterConnection connection, CS101_ASDU asdu, uint8_t qoi);

#endif /* INTERROGATION_H_ */

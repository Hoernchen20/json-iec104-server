#ifndef MONITORING_H_
#define MONITORING_H_

#include <stdint.h>

#include "iec60870_common.h"
#include "cs104_slave.h"

#include "datamodel.h"
#include "json_input.h"

/*
 * Store a received value in the data model. If it changed and a client is
 * connected, send it spontaneously with a time tag. Integrated totals are
 * only stored; they are sent periodically.
 */
void monitoring_handle_message(CS104_Slave slave, const DataMessage *message);

/* Store a received value. An invalid address is reported on the output. */
DatamodelResult monitoring_store(const DataMessage *message);

/*
 * Create the spontaneous ASDU (with time tag) for a value.
 * Returns NULL for types that are not sent spontaneously (M_IT_TB_1).
 */
CS101_ASDU monitoring_create_asdu(CS101_AppLayerParameters parameters, const DataMessage *message, CP56Time2a time);

/*
 * Convert a JSON number to a scaled value: rounded and limited to the int16
 * range. A value outside the range additionally gets the overflow quality.
 */
int16_t monitoring_scaled_value(double value);
QualityDescriptor monitoring_scaled_quality(double value, QualityDescriptor quality);

/* Convert a JSON number to the value of a binary counter reading. */
int32_t monitoring_counter_value(double value);

#endif /* MONITORING_H_ */

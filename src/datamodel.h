#ifndef DATAMODEL_H_
#define DATAMODEL_H_

#include <stdbool.h>
#include <stdint.h>

#include "iec60870_common.h"

#include "server_config.h"

/* Older configurations use the name BASE_ADDRESS_M_IT_NA_1. */
#if !defined(BASE_ADDRESS_M_IT_TB_1) && defined(BASE_ADDRESS_M_IT_NA_1)
#define BASE_ADDRESS_M_IT_TB_1 BASE_ADDRESS_M_IT_NA_1
#endif

#if !defined(NUMBERS_OF_M_ME_TF_1) || !defined(BASE_ADDRESS_M_ME_TF_1) || \
    !defined(NUMBERS_OF_M_ME_TE_1) || !defined(BASE_ADDRESS_M_ME_TE_1)
#error server_config.h needs BASE_ADDRESS_ and NUMBERS_OF_ for M_ME_TF_1 and M_ME_TE_1, see server_config.h.example
#endif

/*
 * Local copy of all monitoring direction values. It is needed to answer the
 * interrogation command and to send values only when they change.
 * All functions are thread safe. Indexes are relative to the base address
 * of the type (0 .. NUMBERS_OF_<type> - 1).
 */

typedef struct {
    bool value;
    QualityDescriptor quality;
} SinglePointData;

typedef struct {
    DoublePointValue value;
    QualityDescriptor quality;
} DoublePointData;

/* Normalized (M_ME_TD_1) and short floating point (M_ME_TF_1) values */
typedef struct {
    float value;
    QualityDescriptor quality;
} MeasuredValueData;

/* Scaled values (M_ME_TE_1) */
typedef struct {
    int16_t value;
    QualityDescriptor quality;
} ScaledValueData;

typedef enum {
    DATAMODEL_UNCHANGED,
    DATAMODEL_CHANGED,
    DATAMODEL_INVALID_INDEX
} DatamodelResult;

/* Reset all values to their start values. */
void datamodel_init(void);

DatamodelResult datamodel_update_single_point(int index, bool value, QualityDescriptor quality);
DatamodelResult datamodel_update_double_point(int index, DoublePointValue value, QualityDescriptor quality);
DatamodelResult datamodel_update_measured_value(int index, float value, QualityDescriptor quality);
DatamodelResult datamodel_update_short_float(int index, float value, QualityDescriptor quality);
DatamodelResult datamodel_update_scaled_value(int index, int16_t value, QualityDescriptor quality);
DatamodelResult datamodel_update_integrated_total(int index, int32_t value);

/* Copy all values of a type at once (consistent snapshot). */
void datamodel_get_single_points(SinglePointData out[NUMBERS_OF_M_SP_TB_1]);
void datamodel_get_double_points(DoublePointData out[NUMBERS_OF_M_DP_TB_1]);
void datamodel_get_measured_values(MeasuredValueData out[NUMBERS_OF_M_ME_TD_1]);
void datamodel_get_short_floats(MeasuredValueData out[NUMBERS_OF_M_ME_TF_1]);
void datamodel_get_scaled_values(ScaledValueData out[NUMBERS_OF_M_ME_TE_1]);

/* Set the sequence number of all counters, then copy them. */
void datamodel_get_integrated_totals(struct sBinaryCounterReading out[NUMBERS_OF_M_IT_TB_1], int sequence_number);

#endif /* DATAMODEL_H_ */

#include <pthread.h>
#include <string.h>

#include "datamodel.h"

static SinglePointData single_points[NUMBERS_OF_M_SP_TB_1];
static DoublePointData double_points[NUMBERS_OF_M_DP_TB_1];
static MeasuredValueData measured_values[NUMBERS_OF_M_ME_TD_1];
static MeasuredValueData short_floats[NUMBERS_OF_M_ME_TF_1];
static ScaledValueData scaled_values[NUMBERS_OF_M_ME_TE_1];
static struct sBinaryCounterReading integrated_totals[NUMBERS_OF_M_IT_TB_1];

static pthread_mutex_t single_points_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t double_points_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t measured_values_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t short_floats_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t scaled_values_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t integrated_totals_mutex = PTHREAD_MUTEX_INITIALIZER;

static bool is_valid_index(int index, int count)
{
    return 0 <= index && index < count;
}

void datamodel_init(void)
{
    pthread_mutex_lock(&single_points_mutex);
    memset(single_points, 0, sizeof(single_points));
    pthread_mutex_unlock(&single_points_mutex);

    pthread_mutex_lock(&double_points_mutex);
    for (int i = 0; i < NUMBERS_OF_M_DP_TB_1; i++) {
        double_points[i].value = IEC60870_DOUBLE_POINT_OFF;
        double_points[i].quality = IEC60870_QUALITY_GOOD;
    }
    pthread_mutex_unlock(&double_points_mutex);

    pthread_mutex_lock(&measured_values_mutex);
    memset(measured_values, 0, sizeof(measured_values));
    pthread_mutex_unlock(&measured_values_mutex);

    pthread_mutex_lock(&short_floats_mutex);
    memset(short_floats, 0, sizeof(short_floats));
    pthread_mutex_unlock(&short_floats_mutex);

    pthread_mutex_lock(&scaled_values_mutex);
    memset(scaled_values, 0, sizeof(scaled_values));
    pthread_mutex_unlock(&scaled_values_mutex);

    pthread_mutex_lock(&integrated_totals_mutex);
    for (int i = 0; i < NUMBERS_OF_M_IT_TB_1; i++) {
        BinaryCounterReading_create(&integrated_totals[i], 0, 0, false, false, false);
    }
    pthread_mutex_unlock(&integrated_totals_mutex);
}

DatamodelResult datamodel_update_single_point(int index, bool value, QualityDescriptor quality)
{
    if (!is_valid_index(index, NUMBERS_OF_M_SP_TB_1)) {
        return DATAMODEL_INVALID_INDEX;
    }

    DatamodelResult result = DATAMODEL_UNCHANGED;
    pthread_mutex_lock(&single_points_mutex);
    if (single_points[index].value != value || single_points[index].quality != quality) {
        single_points[index].value = value;
        single_points[index].quality = quality;
        result = DATAMODEL_CHANGED;
    }
    pthread_mutex_unlock(&single_points_mutex);

    return result;
}

DatamodelResult datamodel_update_double_point(int index, DoublePointValue value, QualityDescriptor quality)
{
    if (!is_valid_index(index, NUMBERS_OF_M_DP_TB_1)) {
        return DATAMODEL_INVALID_INDEX;
    }

    DatamodelResult result = DATAMODEL_UNCHANGED;
    pthread_mutex_lock(&double_points_mutex);
    if (double_points[index].value != value || double_points[index].quality != quality) {
        double_points[index].value = value;
        double_points[index].quality = quality;
        result = DATAMODEL_CHANGED;
    }
    pthread_mutex_unlock(&double_points_mutex);

    return result;
}

DatamodelResult datamodel_update_measured_value(int index, float value, QualityDescriptor quality)
{
    if (!is_valid_index(index, NUMBERS_OF_M_ME_TD_1)) {
        return DATAMODEL_INVALID_INDEX;
    }

    DatamodelResult result = DATAMODEL_UNCHANGED;
    pthread_mutex_lock(&measured_values_mutex);
    if (measured_values[index].value != value || measured_values[index].quality != quality) {
        measured_values[index].value = value;
        measured_values[index].quality = quality;
        result = DATAMODEL_CHANGED;
    }
    pthread_mutex_unlock(&measured_values_mutex);

    return result;
}

DatamodelResult datamodel_update_short_float(int index, float value, QualityDescriptor quality)
{
    if (!is_valid_index(index, NUMBERS_OF_M_ME_TF_1)) {
        return DATAMODEL_INVALID_INDEX;
    }

    DatamodelResult result = DATAMODEL_UNCHANGED;
    pthread_mutex_lock(&short_floats_mutex);
    if (short_floats[index].value != value || short_floats[index].quality != quality) {
        short_floats[index].value = value;
        short_floats[index].quality = quality;
        result = DATAMODEL_CHANGED;
    }
    pthread_mutex_unlock(&short_floats_mutex);

    return result;
}

DatamodelResult datamodel_update_scaled_value(int index, int16_t value, QualityDescriptor quality)
{
    if (!is_valid_index(index, NUMBERS_OF_M_ME_TE_1)) {
        return DATAMODEL_INVALID_INDEX;
    }

    DatamodelResult result = DATAMODEL_UNCHANGED;
    pthread_mutex_lock(&scaled_values_mutex);
    if (scaled_values[index].value != value || scaled_values[index].quality != quality) {
        scaled_values[index].value = value;
        scaled_values[index].quality = quality;
        result = DATAMODEL_CHANGED;
    }
    pthread_mutex_unlock(&scaled_values_mutex);

    return result;
}

DatamodelResult datamodel_update_integrated_total(int index, int32_t value)
{
    if (!is_valid_index(index, NUMBERS_OF_M_IT_TB_1)) {
        return DATAMODEL_INVALID_INDEX;
    }

    DatamodelResult result = DATAMODEL_UNCHANGED;
    pthread_mutex_lock(&integrated_totals_mutex);
    if (BinaryCounterReading_getValue(&integrated_totals[index]) != value) {
        BinaryCounterReading_setValue(&integrated_totals[index], value);
        result = DATAMODEL_CHANGED;
    }
    pthread_mutex_unlock(&integrated_totals_mutex);

    return result;
}

void datamodel_get_single_points(SinglePointData out[NUMBERS_OF_M_SP_TB_1])
{
    pthread_mutex_lock(&single_points_mutex);
    memcpy(out, single_points, sizeof(single_points));
    pthread_mutex_unlock(&single_points_mutex);
}

void datamodel_get_double_points(DoublePointData out[NUMBERS_OF_M_DP_TB_1])
{
    pthread_mutex_lock(&double_points_mutex);
    memcpy(out, double_points, sizeof(double_points));
    pthread_mutex_unlock(&double_points_mutex);
}

void datamodel_get_measured_values(MeasuredValueData out[NUMBERS_OF_M_ME_TD_1])
{
    pthread_mutex_lock(&measured_values_mutex);
    memcpy(out, measured_values, sizeof(measured_values));
    pthread_mutex_unlock(&measured_values_mutex);
}

void datamodel_get_short_floats(MeasuredValueData out[NUMBERS_OF_M_ME_TF_1])
{
    pthread_mutex_lock(&short_floats_mutex);
    memcpy(out, short_floats, sizeof(short_floats));
    pthread_mutex_unlock(&short_floats_mutex);
}

void datamodel_get_scaled_values(ScaledValueData out[NUMBERS_OF_M_ME_TE_1])
{
    pthread_mutex_lock(&scaled_values_mutex);
    memcpy(out, scaled_values, sizeof(scaled_values));
    pthread_mutex_unlock(&scaled_values_mutex);
}

void datamodel_get_integrated_totals(struct sBinaryCounterReading out[NUMBERS_OF_M_IT_TB_1], int sequence_number)
{
    pthread_mutex_lock(&integrated_totals_mutex);
    for (int i = 0; i < NUMBERS_OF_M_IT_TB_1; i++) {
        BinaryCounterReading_setSequenceNumber(&integrated_totals[i], sequence_number);
    }
    memcpy(out, integrated_totals, sizeof(integrated_totals));
    pthread_mutex_unlock(&integrated_totals_mutex);
}

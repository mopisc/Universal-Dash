#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    SIGNAL_RPM,
    SIGNAL_INJECTOR_PULSEWIDTH,
    SIGNAL_FUEL_FLOW,
    SIGNAL_CLOSED_LOOP_STATUS,
    SIGNAL_DUTY_CYCLE,
    SIGNAL_AFR_LEFT,
    SIGNAL_CLOSED_LOOP_COMPENSATION,
    SIGNAL_TARGET_AFR,
    SIGNAL_AFR_RIGHT,
    SIGNAL_IGNITION_TIMING,
    SIGNAL_AFR_AVERAGE,
    SIGNAL_MAP,
    SIGNAL_KNOCK_RETARD,
    SIGNAL_MAT,
    SIGNAL_TPS,
    SIGNAL_BAROMETRIC_PRESSURE,
    SIGNAL_COOLANT_TEMP,
    SIGNAL_OIL_PRESSURE,
    SIGNAL_VOLTAGE,
    SIGNAL_PEDAL_POSITION,
    SIGNAL_FUEL_PRESSURE,
    SIGNAL_BOOST_GEAR,
    SIGNAL_BOOST_SPEED,
    SIGNAL_BOOST_STAGE,
    SIGNAL_TARGET_BOOST,
    SIGNAL_BOOST_TIME,
    SIGNAL_BOOST_SOLENOID_DUTY,
    SIGNAL_BOOST_PRESSURE,
    SIGNAL_N2O_STAGE_1,
    SIGNAL_WATER_METH_INJECTION,
    SIGNAL_N2O_STAGE_3,
    SIGNAL_N2O_STAGE_2,
    SIGNAL_GEAR,
    SIGNAL_N2O_STAGE_4,
    SIGNAL_LINE_PRESSURE,
    SIGNAL_SPEED,
    SIGNAL_INPUT_SHAFT_SPEED,
    SIGNAL_LINE_TEMP,
    SIGNAL_COUNT
} signal_id_t;

typedef struct {
    float value;
    int64_t updated_us;
    bool valid;
} signal_value_t;

void signal_store_init(void);
void signal_set(signal_id_t id, float value, int64_t updated_us);
bool signal_get(signal_id_t id, signal_value_t *out);
const char *signal_name(signal_id_t id);
const char *signal_unit(signal_id_t id);
const char *signal_display_label(signal_id_t id);

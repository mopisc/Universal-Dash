#include "signals.h"

#include <string.h>

static signal_value_t values[SIGNAL_COUNT];

void signal_store_init(void) { memset(values, 0, sizeof(values)); }

void signal_set(signal_id_t id, float value, int64_t updated_us)
{
    if (id < SIGNAL_COUNT) values[id] = (signal_value_t){value, updated_us, true};
}

bool signal_get(signal_id_t id, signal_value_t *out)
{
    if (id >= SIGNAL_COUNT || out == NULL || !values[id].valid) return false;
    *out = values[id];
    return true;
}

const char *signal_name(signal_id_t id)
{
    static const char *names[SIGNAL_COUNT] = {
        "RPM", "Injector Pulsewidth", "Fuel Flow", "Closed Loop Status", "Duty Cycle", "AFR Left",
        "Closed Loop Compensation", "Target AFR", "AFR Right", "Ignition Timing",
        "AFR Average", "Manifold Air Pressure", "Knock Retard", "Manifold Air Temperature",
        "Throttle Position", "Barometric Pressure", "Coolant Temperature", "Oil Pressure",
        "Battery Voltage", "Pedal Position", "Fuel Pressure", "Boost Gear", "Boost Speed",
        "Boost Stage", "Target Boost", "Boost Time", "Boost Solenoid Duty Cycle", "Boost",
        "N2O Stage 1", "Water Meth Injection", "N2O Stage 3", "N2O Stage 2", "Gear",
        "N2O Stage 4", "Line Pressure", "Speed", "Input Shaft Speed", "Line Temperature"
    };
    return id < SIGNAL_COUNT ? names[id] : "Unknown";
}

const char *signal_unit(signal_id_t id)
{
    static const char *units[SIGNAL_COUNT] = {
        "RPM", "ms", "lb/h", "bool", "%", "AFR", "%", "AFR", "AFR", "deg", "AFR",
        "kPa", "deg", "F", "%", "kPa", "F", "psi", "V", "%", "psi", "", "mph", "",
        "psi", "s", "%", "psi", "%", "%", "%", "%", "", "%", "%", "mph", "RPM", "F"
    };
    return id < SIGNAL_COUNT ? units[id] : "";
}

const char *signal_display_label(signal_id_t id)
{
    return id == SIGNAL_VOLTAGE ? "Volts" : signal_name(id);
}

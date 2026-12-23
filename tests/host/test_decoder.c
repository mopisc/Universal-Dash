#include "holley_protocol.h"
#include "signals.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static can_frame_t documented_frame(uint32_t id, const uint8_t data[8])
{
    can_frame_t frame = {.id = id, .dlc = 8, .extended = true, .timestamp_us = 1234};
    for (unsigned i = 0; i < 8; ++i) frame.data[i] = data[i];
    return frame;
}

static void expect_value(signal_id_t id, float expected)
{
    signal_value_t value;
    assert(signal_get(id, &value));
    assert(value.value == expected);
}

int main(void)
{
    signal_store_init();
    assert(holley_protocol_init(HOLLEY_PLATFORM_DOMINATOR) == ESP_OK);

    /* Holley's published example: 0x1E001000, RTC=0, RPM=7500.0. */
    const uint8_t rpm_payload[8] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x1d, 0x4c, 0x00};
    can_frame_t rpm = documented_frame(0x1E001000u, rpm_payload);
    assert(holley_protocol_decode(&rpm) == ESP_OK);
    expect_value(SIGNAL_RPM, 7500.0f);
    uint32_t rtc = UINT32_MAX;
    assert(holley_protocol_get_rtc_ms(&rtc));
    assert(rtc == 0u);

    /* Holley's published example: 0x1E021000, baro=100.96875, CTS=130.5. */
    const uint8_t pressure_payload[8] = {0x00, 0x00, 0x64, 0xf8, 0x00, 0x00, 0x82, 0x80};
    can_frame_t pressure = documented_frame(0x1E021000u, pressure_payload);
    assert(holley_protocol_decode(&pressure) == ESP_OK);
    expect_value(SIGNAL_BAROMETRIC_PRESSURE, 100.96875f);
    expect_value(SIGNAL_COOLANT_TEMP, 130.5f);

    /* Holley's published example: 0x1E025000, oil=10.25, battery=13.796875. */
    const uint8_t oil_voltage_payload[8] = {0x00, 0x00, 0x0a, 0x40, 0x00, 0x00, 0x0d, 0xcc};
    can_frame_t oil_voltage = documented_frame(0x1E025000u, oil_voltage_payload);
    assert(holley_protocol_decode(&oil_voltage) == ESP_OK);
    expect_value(SIGNAL_OIL_PRESSURE, 10.25f);
    expect_value(SIGNAL_VOLTAGE, 13.796875f);

    /* Field mutations exercise the protocol's documented fixed ID fields. */
    can_frame_t bad = rpm;
    bad.id ^= (1u << 28); /* command bit */
    assert(holley_protocol_decode(&bad) == ESP_ERR_NOT_FOUND);
    bad = rpm;
    bad.id ^= (1u << 25); /* target ID */
    assert(holley_protocol_decode(&bad) == ESP_ERR_NOT_FOUND);
    bad = rpm;
    bad.id ^= (1u << 11); /* source ID */
    assert(holley_protocol_decode(&bad) == ESP_ERR_NOT_FOUND);
    bad = rpm;
    bad.id |= (1u << 29); /* outside 29-bit CAN identifier */
    assert(holley_protocol_decode(&bad) == ESP_ERR_NOT_FOUND);
    bad = rpm;
    bad.extended = false;
    assert(holley_protocol_decode(&bad) == ESP_ERR_INVALID_ARG);
    bad = rpm;
    bad.dlc = 7;
    assert(holley_protocol_decode(&bad) == ESP_ERR_INVALID_ARG);

    assert(holley_protocol_init(HOLLEY_PLATFORM_SNIPER_V2) == ESP_ERR_NOT_SUPPORTED);
    assert(holley_protocol_decode(&rpm) == ESP_ERR_NOT_SUPPORTED);
    puts("host decoder tests passed");
    return 0;
}

#include "holley_protocol.h"
#include "signals.h"

#include <stddef.h>

#define HEFI_SERIAL_MASK 0xFFFFF800u
#define CAN_ID_29BIT_MAX 0x1FFFFFFFu
#define HEFI_COMMAND     1u
#define HEFI_BROADCAST_TARGET 7u
#define HEFI_SOURCE_ID   2u

/* Protocol source: NHRA EFI Specifications Rev 10, pp. 95-98,
   "HEFI 3rd Party CAN Communications Protocol" (Holley, 2015):
   https://www.nhraracer.com/Files/Tech/NHRA_EFI_Specifications_Rev10.pdf#page=102 */

typedef struct {
    uint16_t index;
    signal_id_t first;
    signal_id_t second;
} packet_map_t;

/* Index assignments and byte ordering follow Holley's published HEFI table. */
static const packet_map_t packets[] = {
    {0, SIGNAL_COUNT, SIGNAL_RPM}, /* bytes [0..3] RTC u32; [4..7] RPM */
    {1, SIGNAL_INJECTOR_PULSEWIDTH, SIGNAL_FUEL_FLOW},
    {2, SIGNAL_CLOSED_LOOP_STATUS, SIGNAL_DUTY_CYCLE},
    {3, SIGNAL_AFR_LEFT, SIGNAL_CLOSED_LOOP_COMPENSATION},
    {4, SIGNAL_TARGET_AFR, SIGNAL_AFR_RIGHT},
    {5, SIGNAL_IGNITION_TIMING, SIGNAL_AFR_AVERAGE},
    {6, SIGNAL_MAP, SIGNAL_KNOCK_RETARD},
    {7, SIGNAL_MAT, SIGNAL_TPS},
    {8, SIGNAL_BAROMETRIC_PRESSURE, SIGNAL_COOLANT_TEMP},
    {9, SIGNAL_OIL_PRESSURE, SIGNAL_VOLTAGE},
    {10, SIGNAL_PEDAL_POSITION, SIGNAL_FUEL_PRESSURE},
    {11, SIGNAL_BOOST_GEAR, SIGNAL_COUNT}, /* Main Rev Limit status encoding unspecified */
    {12, SIGNAL_BOOST_SPEED, SIGNAL_BOOST_STAGE},
    {13, SIGNAL_TARGET_BOOST, SIGNAL_BOOST_TIME},
    {14, SIGNAL_BOOST_SOLENOID_DUTY, SIGNAL_BOOST_PRESSURE},
    {15, SIGNAL_N2O_STAGE_1, SIGNAL_WATER_METH_INJECTION},
    {16, SIGNAL_N2O_STAGE_3, SIGNAL_N2O_STAGE_2},
    {17, SIGNAL_GEAR, SIGNAL_N2O_STAGE_4},
    {18, SIGNAL_LINE_PRESSURE, SIGNAL_SPEED},
    {19, SIGNAL_INPUT_SHAFT_SPEED, SIGNAL_LINE_TEMP},
};

static holley_platform_t active_platform;
static bool protocol_ready;
static uint32_t last_rtc_ms;
static bool rtc_valid;

bool holley_protocol_get_rtc_ms(uint32_t *rtc_ms)
{
    if (rtc_ms == NULL || !rtc_valid) return false;
    *rtc_ms = last_rtc_ms;
    return true;
}

bool holley_protocol_is_supported(holley_platform_t platform)
{
    return platform == HOLLEY_PLATFORM_DOMINATOR || platform == HOLLEY_PLATFORM_TERMINATOR_X;
}

esp_err_t holley_protocol_init(holley_platform_t platform)
{
    protocol_ready = false;
    rtc_valid = false;
    if (!holley_protocol_is_supported(platform)) return ESP_ERR_NOT_SUPPORTED;
    active_platform = platform;
    protocol_ready = true;
    return ESP_OK;
}

static int32_t read_i32_be(const uint8_t *p)
{
    uint32_t raw = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
                   ((uint32_t)p[2] << 8) | p[3];
    return (int32_t)raw;
}

esp_err_t holley_protocol_decode(const can_frame_t *frame)
{
    if (frame == NULL || !frame->extended || frame->dlc != 8) return ESP_ERR_INVALID_ARG;
    if (!protocol_ready || !holley_protocol_is_supported(active_platform)) return ESP_ERR_NOT_SUPPORTED;

    /* Holley's published ID layout: command[28], target[27:25],
       channel/index[24:14], HEFI source[13:11], ECU serial[10:0]. */
    if (frame->id > CAN_ID_29BIT_MAX) return ESP_ERR_NOT_FOUND;
    const uint32_t command = (frame->id >> 28) & 0x1u;
    const uint32_t target = (frame->id >> 25) & 0x7u;
    const uint32_t source = (frame->id >> 11) & 0x7u;
    if (command != HEFI_COMMAND || target != HEFI_BROADCAST_TARGET || source != HEFI_SOURCE_ID) {
        return ESP_ERR_NOT_FOUND;
    }

    /* Clearing the documented lower 11-bit ECU serial yields the channel ID. */
    const uint32_t base = frame->id & HEFI_SERIAL_MASK;
    const uint16_t index = (uint16_t)((base >> 14) & 0x7FFu);

    for (size_t i = 0; i < sizeof(packets) / sizeof(packets[0]); ++i) {
        if (packets[i].index != index) continue;
        if (index == 0) {
            last_rtc_ms = ((uint32_t)frame->data[0] << 24) |
                          ((uint32_t)frame->data[1] << 16) |
                          ((uint32_t)frame->data[2] << 8) | frame->data[3];
            rtc_valid = true;
            signal_set(SIGNAL_RPM, (float)read_i32_be(&frame->data[4]) / 256.0f, frame->timestamp_us);
        } else {
            /* Closed Loop Status is documented On/Off, but its raw encoding is
               unspecified. Preserve safety by leaving it unavailable. */
            if (packets[i].first != SIGNAL_CLOSED_LOOP_STATUS) {
                signal_set(packets[i].first, (float)read_i32_be(&frame->data[0]) / 256.0f, frame->timestamp_us);
            }
            if (packets[i].second != SIGNAL_COUNT) {
                signal_set(packets[i].second, (float)read_i32_be(&frame->data[4]) / 256.0f, frame->timestamp_us);
            }
        }
        return ESP_OK;
    }
    return ESP_ERR_NOT_FOUND;
}

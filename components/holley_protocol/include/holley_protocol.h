#pragma once

#include "can_transport.h"
#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    HOLLEY_PLATFORM_DOMINATOR,
    HOLLEY_PLATFORM_TERMINATOR_X,
    HOLLEY_PLATFORM_SNIPER_V2,
    HOLLEY_PLATFORM_OTHER
} holley_platform_t;

esp_err_t holley_protocol_init(holley_platform_t platform);
esp_err_t holley_protocol_decode(const can_frame_t *frame);
bool holley_protocol_is_supported(holley_platform_t platform);
bool holley_protocol_get_rtc_ms(uint32_t *rtc_ms);

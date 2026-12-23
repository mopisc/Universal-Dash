#pragma once

#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t id;
    uint8_t data[8];
    uint8_t dlc;
    bool extended;
    int64_t timestamp_us;
} can_frame_t;

esp_err_t can_transport_start(void);
esp_err_t can_transport_receive(can_frame_t *frame, uint32_t timeout_ms);

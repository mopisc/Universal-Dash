#pragma once

#include "esp_err.h"
#include <stdbool.h>

typedef enum {
    BOARD_IO_MODE_USB,
    BOARD_IO_MODE_CAN,
} board_io_mode_t;

esp_err_t board_support_init(board_io_mode_t *selected_mode);
bool board_can_termination_expected_enabled(void);

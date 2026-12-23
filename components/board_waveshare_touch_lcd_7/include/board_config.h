#pragma once

#include "driver/gpio.h"

/* Waveshare ESP32-S3-Touch-LCD-7 official board pin assignments. */
#define BOARD_CAN_RX_GPIO GPIO_NUM_19
#define BOARD_CAN_TX_GPIO GPIO_NUM_20
#define BOARD_I2C_SDA_GPIO GPIO_NUM_8
#define BOARD_I2C_SCL_GPIO GPIO_NUM_9
#define BOARD_LCD_WIDTH 800
#define BOARD_LCD_HEIGHT 480

#define BOARD_CH422G_EXIO5_USB_CAN_SELECT 5u

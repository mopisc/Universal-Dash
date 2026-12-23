#include "board_support.h"
#include "board_config.h"

#include "driver/i2c.h"
#include "esp_log.h"
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"

#include <stdint.h>

#define BOARD_I2C_PORT I2C_NUM_0
#define BOARD_I2C_FREQUENCY_HZ CONFIG_BOARD_I2C_FREQUENCY_HZ
#define CH422G_MODE_COMMAND 0x24u
#define CH422G_IO_OUTPUT_COMMAND 0x38u
#define CH422G_OUTPUT_ENABLE 0x01u
#define CH422G_EXIO4_SD_CS_BIT (1u << 4)
#define CH422G_EXIO5_USB_CAN_BIT (1u << BOARD_CH422G_EXIO5_USB_CAN_SELECT)

static const char *TAG = "board_waveshare_7";

static esp_err_t ch422g_write_command(uint8_t command, uint8_t value)
{
    return i2c_master_write_to_device(BOARD_I2C_PORT, command, &value, 1,
                                      pdMS_TO_TICKS(100));
}

bool board_can_termination_expected_enabled(void)
{
#ifdef CONFIG_BOARD_CAN_TERMINATION_JUMPER_ENABLED
    return true;
#else
    return false;
#endif
}

esp_err_t board_support_init(board_io_mode_t *selected_mode)
{
    if (selected_mode == NULL) return ESP_ERR_INVALID_ARG;

    const i2c_config_t i2c_cfg = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = BOARD_I2C_SDA_GPIO,
        .scl_io_num = BOARD_I2C_SCL_GPIO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = BOARD_I2C_FREQUENCY_HZ,
        .clk_flags = 0,
    };
    esp_err_t err = i2c_param_config(BOARD_I2C_PORT, &i2c_cfg);
    if (err != ESP_OK) return err;

    bool owns_i2c_driver = false;
    err = i2c_driver_install(BOARD_I2C_PORT, I2C_MODE_MASTER, 0, 0, 0);
    if (err == ESP_OK) {
        owns_i2c_driver = true;
    } else if (err != ESP_ERR_INVALID_STATE) {
        return err;
    }

    /* CH422G uses command-specific I2C addresses. Follow Waveshare's example
       order: enable outputs at command address 0x24, then write a complete,
       deliberate output mask at 0x38. EXIO0/6/7 stay low; TP and LCD reset
       stay asserted; backlight stays off; SD_CS is high (inactive). */
#if CONFIG_BOARD_IO_MODE_CAN
    const uint8_t output_mask = (uint8_t)(CH422G_EXIO4_SD_CS_BIT | CH422G_EXIO5_USB_CAN_BIT);
    *selected_mode = BOARD_IO_MODE_CAN;
#else
    const uint8_t output_mask = (uint8_t)CH422G_EXIO4_SD_CS_BIT;
    *selected_mode = BOARD_IO_MODE_USB;
#endif
    err = ch422g_write_command(CH422G_MODE_COMMAND, CH422G_OUTPUT_ENABLE);
    if (err != ESP_OK) goto fail_i2c;
    err = ch422g_write_command(CH422G_IO_OUTPUT_COMMAND, output_mask);
    if (err != ESP_OK) goto fail_i2c;

    ESP_LOGI(TAG, "USB/CAN mux selected: %s",
             *selected_mode == BOARD_IO_MODE_CAN ? "CAN" : "USB");
    ESP_LOGI(TAG, "CAN termination jumper expected: %s (physical jumper is manual)",
             board_can_termination_expected_enabled() ? "enabled" : "disabled");
    return ESP_OK;

fail_i2c:
    if (owns_i2c_driver) (void)i2c_driver_delete(BOARD_I2C_PORT);
    return err;
}

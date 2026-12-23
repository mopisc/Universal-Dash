#include "can_transport.h"
#include "board_config.h"

#include "driver/twai.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

esp_err_t can_transport_start(void)
{
    const twai_general_config_t general = TWAI_GENERAL_CONFIG_DEFAULT(
        BOARD_CAN_TX_GPIO, BOARD_CAN_RX_GPIO, TWAI_MODE_LISTEN_ONLY);
    const twai_timing_config_t timing = TWAI_TIMING_CONFIG_1MBITS();
    const twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
    esp_err_t err = twai_driver_install(&general, &timing, &filter);
    if (err != ESP_OK) return err;
    err = twai_start();
    if (err != ESP_OK) {
        (void)twai_driver_uninstall();
    }
    return err;
}

esp_err_t can_transport_receive(can_frame_t *frame, uint32_t timeout_ms)
{
    if (frame == NULL) return ESP_ERR_INVALID_ARG;
    twai_message_t msg = {0};
    esp_err_t err = twai_receive(&msg, pdMS_TO_TICKS(timeout_ms));
    if (err != ESP_OK) return err;
    if (!msg.extd || msg.identifier > 0x1FFFFFFFu) return ESP_ERR_NOT_SUPPORTED;
    frame->id = msg.identifier;
    frame->dlc = msg.data_length_code;
    frame->extended = true;
    frame->timestamp_us = esp_timer_get_time();
    for (unsigned i = 0; i < 8; ++i) frame->data[i] = msg.data[i];
    return ESP_OK;
}

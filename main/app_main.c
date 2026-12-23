#include "can_transport.h"
#include "board_support.h"
#include "display.h"
#include "holley_protocol.h"
#include "signals.h"

#include "esp_log.h"

static const char *TAG = "universal_dash";

void app_main(void)
{
    signal_store_init();
    display_init();

    board_io_mode_t io_mode;
    if (board_support_init(&io_mode) != ESP_OK) {
        ESP_LOGE(TAG, "Waveshare board I/O initialization failed");
        return;
    }

    const holley_platform_t platform = HOLLEY_PLATFORM_DOMINATOR;
    if (holley_protocol_init(platform) != ESP_OK) {
        ESP_LOGE(TAG, "Selected Holley protocol profile is unavailable");
        return;
    }
    if (io_mode == BOARD_IO_MODE_USB) {
        ESP_LOGI(TAG, "USB mode selected; TWAI remains stopped");
        return;
    }
    if (can_transport_start() != ESP_OK) {
        ESP_LOGE(TAG, "CAN transport startup failed");
        return;
    }

    ESP_LOGI(TAG, "Universal Dash ready; selected platform profile %d", platform);
    for (;;) {
        can_frame_t frame;
        if (can_transport_receive(&frame, 100) == ESP_OK) {
            (void)holley_protocol_decode(&frame);
        }
        display_render();
    }
}

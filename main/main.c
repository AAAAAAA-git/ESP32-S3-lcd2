#include <stdio.h>
#include "esp_log.h"
#include "esp_err.h"
#include "esp_psram.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"

#include "pin_config.h"
#include "app_state.h"
#include "lcd_display.h"
#include "touch_driver.h"
#include "ui_main.h"
#include "camera_task.h"
#include "sd_card.h"
#include "wifi_manager.h"
#include "cloud_task.h"
#include "led_control.h"

static const char *TAG = "main";

/* Global queues and event group */
QueueHandle_t camera_cmd_q = NULL;
QueueHandle_t led_cmd_q = NULL;
EventGroupHandle_t app_event_group = NULL;

void app_main(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "  ESP32-S3 Smart Camera");
    ESP_LOGI(TAG, "  Board: Waveshare Touch LCD 2");
    ESP_LOGI(TAG, "========================================");

    /* Phase 0: Platform init */
    esp_psram_init();
    esp_psram_enable();
    ESP_LOGI(TAG, "PSRAM size: %zu MB", esp_psram_get_size() / (1024 * 1024));

    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    /* Create queues and event group */
    camera_cmd_q = xQueueCreate(3, sizeof(cam_cmd_t));
    led_cmd_q = xQueueCreate(5, sizeof(led_cmd_t));
    app_event_group = xEventGroupCreate();
    assert(camera_cmd_q && led_cmd_q && app_event_group);

    /* Phase 1: Display */
    ESP_LOGI(TAG, "Initializing LCD...");
    ESP_ERROR_CHECK(lcd_init());

    ESP_LOGI(TAG, "Initializing touch driver...");
    ESP_ERROR_CHECK(touch_init());

    ESP_LOGI(TAG, "Initializing UI...");
    ESP_ERROR_CHECK(ui_init());

    /* Phase 2: Peripherals */
    ESP_LOGI(TAG, "Initializing SD card...");
    ret = sd_card_mount();
    if (ret == ESP_OK) {
        xEventGroupSetBits(app_event_group, BIT_SD_MOUNTED);
    } else {
        ESP_LOGW(TAG, "SD card not available (continuing without)");
    }

    ESP_LOGI(TAG, "Initializing LEDs...");
    ESP_ERROR_CHECK(led_init());

    /* Phase 3: Camera */
    ESP_LOGI(TAG, "Initializing camera...");
    ESP_ERROR_CHECK(camera_init(camera_cmd_q));
    xEventGroupSetBits(app_event_group, BIT_CAMERA_READY);

    /* Phase 4: WiFi + Cloud */
    ESP_LOGI(TAG, "Connecting WiFi...");
    ESP_ERROR_CHECK(wifi_connect());
    ESP_ERROR_CHECK(cloud_init(led_cmd_q));

    ESP_LOGI(TAG, "System ready!");

    /* Idle loop - cloud task handles LED commands */
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

#include "sd_card.h"
#include "pin_config.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdspi_host.h"
#include <stdio.h>
#include <time.h>

static const char *TAG = "sd_card";
static sdmmc_card_t *card = NULL;

esp_err_t sd_card_mount(void)
{
    esp_err_t ret;

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = LCD_HOST;

    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.gpio_cs = PIN_SD_CS;
    slot_config.host_id = host.slot;

    esp_vfs_fat_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024,
    };

    ret = esp_vfs_fat_sdspi_mount(SD_MOUNT_POINT, &host, &slot_config,
                                   &mount_config, &card);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to mount SD card: %s", esp_err_to_name(ret));
        return ret;
    }

    sdmmc_card_print_info(stdout, card);
    ESP_LOGI(TAG, "SD card mounted at %s", SD_MOUNT_POINT);
    return ESP_OK;
}

esp_err_t sd_save_photo(const uint8_t *data, size_t len,
                         char *out_path, size_t path_len)
{
    if (!data || !len || !card) return ESP_ERR_INVALID_ARG;

    /* Generate filename with timestamp */
    time_t now = time(NULL);
    struct tm timeinfo;
    localtime_r(&now, &timeinfo);

    snprintf(out_path, path_len,
             "%s/photo_%04d%02d%02d_%02d%02d%02d.jpg",
             SD_MOUNT_POINT,
             timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
             timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);

    FILE *f = fopen(out_path, "wb");
    if (!f) {
        ESP_LOGE(TAG, "Failed to create file: %s", out_path);
        return ESP_FAIL;
    }

    size_t written = fwrite(data, 1, len, f);
    fclose(f);

    if (written != len) {
        ESP_LOGE(TAG, "Write incomplete: %zu / %zu bytes", written, len);
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Photo saved: %s (%zu bytes)", out_path, len);
    return ESP_OK;
}

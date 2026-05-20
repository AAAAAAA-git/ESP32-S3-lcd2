#include "camera_task.h"
#include "pin_config.h"
#include "app_state.h"
#include "lcd_display.h"
#include "ui_main.h"
#include "esp_camera.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/semphr.h"
#include <string.h>

static const char *TAG = "camera";

static camera_fb_t *fb_a = NULL;
static camera_fb_t *fb_b = NULL;
static camera_fb_t *current_preview = NULL;

static SemaphoreHandle_t photo_ready_sem = NULL;
static QueueHandle_t camera_cmd_q_local = NULL;

static camera_config_t camera_config = {
    .pin_pwdn       = PIN_CAM_PWDN,
    .pin_reset      = PIN_CAM_RESET,
    .pin_xclk       = PIN_CAM_XCLK,
    .pin_sccb_sda   = PIN_CAM_SIOD,
    .pin_sccb_scl   = PIN_CAM_SIOC,
    .pin_d7         = PIN_CAM_D7,
    .pin_d6         = PIN_CAM_D6,
    .pin_d5         = PIN_CAM_D5,
    .pin_d4         = PIN_CAM_D4,
    .pin_d3         = PIN_CAM_D3,
    .pin_d2         = PIN_CAM_D2,
    .pin_d1         = PIN_CAM_D1,
    .pin_d0         = PIN_CAM_D0,
    .pin_vsync      = PIN_CAM_VSYNC,
    .pin_href       = PIN_CAM_HREF,
    .pin_pclk       = PIN_CAM_PCLK,
    .xclk_freq_hz   = CAM_XCLK_FREQ_HZ,
    .ledc_timer     = LEDC_TIMER_1,
    .ledc_channel   = LEDC_CHANNEL_1,
    .pixel_format   = PIXFORMAT_RGB565,
    .frame_size     = FRAMESIZE_QVGA,
    .jpeg_quality   = 12,
    .fb_count       = 3,
    .grab_mode      = CAMERA_GRAB_WHEN_EMPTY,
    .sccb_i2c_port  = CAM_SCCB_PORT,
};

void camera_get_preview_buffers(void **buf_a, void **buf_b)
{
    if (buf_a) *buf_a = fb_a ? fb_a->buf : NULL;
    if (buf_b) *buf_b = fb_b ? fb_b->buf : NULL;
}

static esp_err_t camera_configure_video(void)
{
    esp_err_t ret;
    esp_camera_deinit();

    camera_config.pixel_format = PIXFORMAT_RGB565;
    camera_config.frame_size = FRAMESIZE_QVGA;
    camera_config.jpeg_quality = 12;
    camera_config.fb_count = 3;
    camera_config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;

    ret = esp_camera_init(&camera_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Camera init for video failed: 0x%x", ret);
        return ret;
    }

    /* Check sensor PID */
    sensor_t *s = esp_camera_sensor_get();
    if (s) {
        ESP_LOGI(TAG, "Sensor PID: 0x%02x", s->id.PID);
        s->set_vflip(s, 0);
        s->set_hmirror(s, 1);
        s->set_brightness(s, 2);
        s->set_saturation(s, -2);
    }

    ESP_LOGI(TAG, "Camera configured for video (QVGA RGB565)");
    return ESP_OK;
}

static esp_err_t camera_configure_photo(void)
{
    esp_camera_deinit();

    /* Try to use JPEG output directly from sensor for 5MP */
    camera_config.pixel_format = PIXFORMAT_JPEG;
    camera_config.frame_size = FRAMESIZE_5MP;
    camera_config.jpeg_quality = CAM_JPEG_QUALITY;
    camera_config.fb_count = 2;
    camera_config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;

    esp_err_t ret = esp_camera_init(&camera_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Camera init for 5MP JPEG failed, fallback to RGB565");
        /* Fallback: RGB565 + HW JPEG encode later */
        camera_config.pixel_format = PIXFORMAT_RGB565;
        camera_config.frame_size = FRAMESIZE_5MP;
        camera_config.fb_count = 2;
        ret = esp_camera_init(&camera_config);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "FATAL: Camera init for 5MP failed: 0x%x", ret);
            return ret;
        }
    }

    s = esp_camera_sensor_get();
    if (s) {
        s->set_vflip(s, 0);
        s->set_hmirror(s, 1);
    }

    ESP_LOGI(TAG, "Camera configured for photo (5MP)");
    return ESP_OK;
}

static void camera_task(void *arg)
{
    cam_cmd_t cmd;
    int64_t last_frame_time = 0;

    while (1) {
        /* Check for commands */
        if (xQueueReceive(camera_cmd_q_local, &cmd, 0) == pdTRUE) {
            if (cmd == CAM_CMD_CAPTURE_PHOTO) {
                ESP_LOGI(TAG, "Photo capture triggered!");
                ui_set_status_text("Switching to photo mode...");

                /* Switch to photo mode */
                camera_configure_photo();

                /* Capture single frame */
                ui_set_status_text("Capturing 5MP photo...");
                camera_fb_t *fb = esp_camera_fb_get();
                if (fb) {
                    size_t photo_size = fb->len;
                    ESP_LOGI(TAG, "Photo captured: %zu bytes", photo_size);

                    /* Save to SD - handled externally */
                    ui_set_status_text("Saving to SD card...");

                    /* Signal cloud task that photo is ready
                     * The actual file path and size will be set by the SD save function */
                    xSemaphoreGive(photo_ready_sem);

                    /* Return frame buffer after upload cloud task copies it */
                    esp_camera_fb_return(fb);
                } else {
                    ESP_LOGE(TAG, "Failed to capture photo");
                }

                /* Switch back to video mode */
                ui_set_status_text("Switching back to video...");
                camera_configure_video();
                ui_set_status_text("VIDEO MODE");
            }
        }

        /* Video preview loop */
        camera_fb_t *fb = esp_camera_fb_get();
        if (fb) {
            /* Update preview on LCD */
            if (lvgl_lock(10)) {
                if (current_preview) {
                    esp_camera_fb_return(current_preview);
                }
                ui_set_camera_preview_source(fb->buf);
                current_preview = fb;
                lvgl_unlock();
            } else {
                esp_camera_fb_return(fb);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

esp_err_t camera_init(QueueHandle_t cmd_q)
{
    camera_cmd_q_local = cmd_q;

    photo_ready_sem = xSemaphoreCreateBinary();
    if (!photo_ready_sem) return ESP_ERR_NO_MEM;

    /* Configure for video mode initially */
    ESP_ERROR_CHECK(camera_configure_video());

    /* Create task */
    xTaskCreatePinnedToCore(camera_task, "camera_task", 8192, NULL, 5,
                            NULL, 1);

    ESP_LOGI(TAG, "Camera task started");
    return ESP_OK;
}

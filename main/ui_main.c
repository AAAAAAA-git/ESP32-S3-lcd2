#include "ui_main.h"
#include "pin_config.h"
#include "app_state.h"
#include "lcd_display.h"
#include "touch_driver.h"
#include "esp_log.h"
#include "lvgl.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

static const char *TAG = "ui";

static lv_obj_t *preview_img = NULL;
static lv_obj_t *capture_btn = NULL;
static lv_obj_t *capture_label = NULL;
static lv_obj_t *status_label = NULL;
static lv_obj_t *photo_screen = NULL;

extern QueueHandle_t camera_cmd_q;

/* Touch indev read callback */
static void touch_indev_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    static touch_data_t touch;
    if (touch_read(&touch) == ESP_OK) {
        data->point.x = touch.x;
        data->point.y = touch.y;
        data->state = touch.pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

/* Capture button event handler */
static void on_capture_click(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "Capture button pressed!");
        cam_cmd_t cmd = CAM_CMD_CAPTURE_PHOTO;
        if (camera_cmd_q) {
            xQueueSend(camera_cmd_q, &cmd, 0);
        }
        /* Visual feedback */
        lv_label_set_text(capture_label, "CAPTURING...");
        lv_obj_add_state(capture_btn, LV_STATE_DISABLED);
    }
}

esp_err_t ui_init(void)
{
    lv_obj_t *screen = lv_screen_active();

    /* ===== Video Preview Screen ===== */

    /* Camera preview image area */
    preview_img = lv_image_create(screen);
    lv_obj_set_pos(preview_img, 0, 0);
    lv_obj_set_size(preview_img, LCD_H_RES, LCD_V_RES - 48);

    /* Status label (overlay on preview) */
    status_label = lv_label_create(screen);
    lv_obj_set_style_text_color(status_label, LV_COLOR_MAKE(0, 255, 0), 0);
    lv_obj_set_style_bg_color(status_label, LV_COLOR_MAKE(0, 0, 0), 0);
    lv_obj_set_style_bg_opa(status_label, LV_OPA_50, 0);
    lv_label_set_text(status_label, "VIDEO MODE");
    lv_obj_set_pos(status_label, 4, 4);

    /* Capture button */
    capture_btn = lv_button_create(screen);
    lv_obj_set_pos(capture_btn, 0, LCD_V_RES - 48);
    lv_obj_set_size(capture_btn, LCD_H_RES, 48);
    lv_obj_add_event_cb(capture_btn, on_capture_click, LV_EVENT_CLICKED, NULL);

    capture_label = lv_label_create(capture_btn);
    lv_label_set_text(capture_label, "CAPTURE PHOTO");
    lv_obj_center(capture_label);

    /* ===== Photo Screen (hidden initially) ===== */
    photo_screen = lv_obj_create(NULL);
    lv_obj_set_size(photo_screen, LCD_H_RES, LCD_V_RES);
    lv_obj_add_flag(photo_screen, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *photo_status_label = lv_label_create(photo_screen);
    lv_label_set_text(photo_status_label, "Processing...\nSaving to SD card...");
    lv_obj_center(photo_status_label);
    lv_obj_set_style_text_align(photo_status_label, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_t *back_btn = lv_button_create(photo_screen);
    lv_obj_set_pos(back_btn, 0, LCD_V_RES - 48);
    lv_obj_set_size(back_btn, LCD_H_RES, 48);
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "BACK TO CAMERA");
    lv_obj_center(back_label);
    lv_obj_add_event_cb(back_btn, NULL, LV_EVENT_CLICKED, NULL);

    /* Touch input device */
    lv_indev_t *touch_indev = lv_indev_create();
    lv_indev_set_type(touch_indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(touch_indev, touch_indev_read);

    ESP_LOGI(TAG, "UI initialized");
    return ESP_OK;
}

void ui_set_camera_preview_source(void *buf)
{
    if (lvgl_lock(100)) {
        if (preview_img && buf) {
            lv_image_set_src(preview_img, buf);
        }
        lvgl_unlock();
    }
}

void ui_set_status_text(const char *text)
{
    if (lvgl_lock(100)) {
        if (status_label) {
            lv_label_set_text(status_label, text);
        }
        lvgl_unlock();
    }
}

void ui_show_photo_screen(bool show)
{
    if (lvgl_lock(100)) {
        if (photo_screen) {
            if (show) {
                lv_obj_remove_flag(photo_screen, LV_OBJ_FLAG_HIDDEN);
                lv_screen_load(photo_screen);
            } else {
                lv_obj_add_flag(photo_screen, LV_OBJ_FLAG_HIDDEN);
                lv_screen_load(lv_layer_top());
                if (capture_btn) {
                    lv_obj_remove_state(capture_btn, LV_STATE_DISABLED);
                }
                if (capture_label) {
                    lv_label_set_text(capture_label, "CAPTURE PHOTO");
                }
            }
        }
        lvgl_unlock();
    }
}

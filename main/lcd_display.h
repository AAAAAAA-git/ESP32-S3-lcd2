#pragma once

#include "esp_err.h"
#include "lvgl.h"
#include <stdbool.h>

esp_err_t lcd_init(void);
lv_display_t *lcd_get_lvgl_display(void);
void lcd_set_backlight(uint8_t brightness);

/* LVGL thread-safe lock for cross-task access */
bool lvgl_lock(int timeout_ms);
void lvgl_unlock(void);

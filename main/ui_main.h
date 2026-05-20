#pragma once

#include "esp_err.h"

esp_err_t ui_init(void);
void ui_set_camera_preview_source(void *buf);
void ui_set_status_text(const char *text);
void ui_show_photo_screen(bool show);

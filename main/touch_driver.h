#pragma once

#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool pressed;
    uint16_t x;
    uint16_t y;
} touch_data_t;

esp_err_t touch_init(void);
esp_err_t touch_read(touch_data_t *data);

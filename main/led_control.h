#pragma once

#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

esp_err_t led_init(void);
void led_set(uint8_t index, bool state);

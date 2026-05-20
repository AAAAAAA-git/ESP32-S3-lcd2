#pragma once

#include "esp_err.h"
#include <stddef.h>

esp_err_t sd_card_mount(void);
esp_err_t sd_save_photo(const uint8_t *data, size_t len, char *out_path, size_t path_len);

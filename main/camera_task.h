#pragma once

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

esp_err_t camera_init(QueueHandle_t cmd_q);
void camera_get_preview_buffers(void **buf_a, void **buf_b);

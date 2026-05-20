#include "led_control.h"
#include "pin_config.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "led";
static const gpio_num_t led_pins[LED_COUNT] = {
    PIN_LED_0,
    PIN_LED_1,
    PIN_LED_2,
};

esp_err_t led_init(void)
{
    for (int i = 0; i < LED_COUNT; i++) {
        gpio_config_t cfg = {
            .pin_bit_mask = (1ULL << led_pins[i]),
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        ESP_ERROR_CHECK(gpio_config(&cfg));
        gpio_set_level(led_pins[i], 0);
    }
    ESP_LOGI(TAG, "LEDs initialized (GPIO %d, %d, %d)",
             led_pins[0], led_pins[1], led_pins[2]);
    return ESP_OK;
}

void led_set(uint8_t index, bool state)
{
    if (index < LED_COUNT) {
        gpio_set_level(led_pins[index], state ? 1 : 0);
        ESP_LOGI(TAG, "LED %d -> %s", index, state ? "ON" : "OFF");
    }
}

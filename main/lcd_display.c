#include "lcd_display.h"
#include "pin_config.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_st7789.h"
#include "esp_log.h"
#include "driver/spi_master.h"
#include "driver/ledc.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "lcd";

static esp_lcd_panel_handle_t panel = NULL;
static lv_display_t *lvgl_disp = NULL;
static SemaphoreHandle_t lvgl_mutex = NULL;

static const lv_color16_t black = LV_COLOR_MAKE(0, 0, 0);

/* Backlight PWM */
static void backlight_init(void)
{
    ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ledc_timer_config(&timer);

    ledc_channel_config_t ch = {
        .gpio_num = PIN_LCD_BACKLIGHT,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0,
    };
    ledc_channel_config(&ch);
}

void lcd_set_backlight(uint8_t brightness)
{
    uint32_t duty = (uint32_t)brightness * 1023 / 255;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

/* LVGL display flush callback */
static void lvgl_flush_cb(lv_display_t *disp, const lv_area_t *area,
                          uint8_t *px_map)
{
    uint16_t *buf = (uint16_t *)px_map;
    int w = area->x2 - area->x1 + 1;
    int h = area->y2 - area->y1 + 1;

    esp_lcd_panel_draw_bitmap(panel, area->x1, area->y1,
                              area->x2 + 1, area->y2 + 1, buf);
    lv_display_flush_ready(disp);
}

/* LVGL tick timer */
static void lvgl_tick_timer(void *arg)
{
    lv_tick_inc(2);
}

/* LVGL task */
static void lvgl_task(void *arg)
{
    uint32_t task_delay_ms = 5;

    while (1) {
        if (lvgl_mutex) {
            if (xSemaphoreTake(lvgl_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
                uint32_t next = lv_timer_handler();
                task_delay_ms = next == UINT32_MAX ? 5 : next;
                xSemaphoreGive(lvgl_mutex);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(task_delay_ms));
    }
}

bool lvgl_lock(int timeout_ms)
{
    if (!lvgl_mutex) return false;
    return xSemaphoreTake(lvgl_mutex, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}

void lvgl_unlock(void)
{
    if (lvgl_mutex) xSemaphoreGive(lvgl_mutex);
}

esp_err_t lcd_init(void)
{
    lvgl_mutex = xSemaphoreCreateMutex();
    if (!lvgl_mutex) {
        ESP_LOGE(TAG, "Failed to create LVGL mutex");
        return ESP_ERR_NO_MEM;
    }

    /* Backlight PWM */
    backlight_init();
    lcd_set_backlight(0);

    /* SPI bus */
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = PIN_LCD_MOSI,
        .miso_io_num = PIN_LCD_MISO,
        .sclk_io_num = PIN_LCD_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LCD_H_RES * LCD_V_RES * 2,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &bus_cfg, SPI_DMA_CH_AUTO));

    ESP_LOGI(TAG, "SPI bus initialized (SPI%d)", LCD_HOST);

    /* Panel IO */
    esp_lcd_panel_io_spi_config_t io_cfg = {
        .cs_gpio_num = PIN_LCD_CS,
        .dc_gpio_num = PIN_LCD_DC,
        .spi_mode = 2,
        .pclk_hz = LCD_PIXEL_CLOCK,
        .trans_queue_depth = 10,
        .on_color_trans_done = NULL,
        .user_ctx = NULL,
    };
    esp_lcd_panel_io_handle_t io_handle = NULL;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST,
                                              &io_cfg, &io_handle));

    /* ST7789 panel */
    esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = PIN_LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .bits_per_pixel = 16,
        .vendor_config = NULL,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle, &panel_cfg, &panel));

    /* Init panel */
    esp_lcd_panel_reset(panel);
    esp_lcd_panel_init(panel);
    esp_lcd_panel_invert_color(panel, true);
    esp_lcd_panel_swap_xy(panel, true);
    esp_lcd_panel_mirror(panel, false, true);
    esp_lcd_panel_set_gap(panel, 0, 0);

    /* Clear display */
    esp_lcd_panel_draw_bitmap(panel, 0, 0, LCD_H_RES, LCD_V_RES,
                              (const void *)&black);

    esp_lcd_panel_disp_on_off(panel, true);

    /* LVGL init */
    lv_init();

    /* Allocate draw buffers from PSRAM */
    size_t buf_size = LCD_H_RES * 40 * sizeof(lv_color_t);
    lv_color_t *buf1 = heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM);
    lv_color_t *buf2 = heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM);
    assert(buf1 && buf2);

    lvgl_disp = lv_display_create(LCD_H_RES, LCD_V_RES);
    lv_display_set_flush_cb(lvgl_disp, lvgl_flush_cb);
    lv_display_set_buffers(lvgl_disp, buf1, buf2, buf_size,
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_color_format(lvgl_disp, LV_COLOR_FORMAT_RGB565);

    /* Tick timer */
    const esp_timer_create_args_t tick_args = {
        .callback = lvgl_tick_timer,
        .name = "lvgl_tick",
    };
    esp_timer_handle_t tick_timer = NULL;
    esp_timer_create(&tick_args, &tick_timer);
    esp_timer_start_periodic(tick_timer, 2000);

    /* LVGL task */
    xTaskCreatePinnedToCore(lvgl_task, "lvgl_task", 8192, NULL, 4,
                            NULL, 0);

    lcd_set_backlight(255);
    ESP_LOGI(TAG, "LCD+LVGL initialized");

    return ESP_OK;
}

lv_display_t *lcd_get_lvgl_display(void)
{
    return lvgl_disp;
}

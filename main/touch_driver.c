#include "touch_driver.h"
#include "pin_config.h"
#include "driver/i2c_master.h"
#include "esp_log.h"

static const char *TAG = "touch";
static i2c_master_dev_handle_t dev_handle = NULL;

esp_err_t touch_init(void)
{
    /* I2C bus config */
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = TOUCH_I2C_PORT,
        .sda_io_num = PIN_TOUCH_SDA,
        .scl_io_num = PIN_TOUCH_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags = {
            .enable_internal_pullup = true,
        },
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &bus));

    /* Device config */
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = TOUCH_I2C_ADDR,
        .scl_speed_hz = TOUCH_FREQ_HZ,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dev_cfg, &dev_handle));

    ESP_LOGI(TAG, "CST816D initialized at I2C addr 0x%02x", TOUCH_I2C_ADDR);
    return ESP_OK;
}

esp_err_t touch_read(touch_data_t *data)
{
    if (!dev_handle) return ESP_FAIL;

    uint8_t reg_addr = 0x00;
    uint8_t buf[10] = {0};

    esp_err_t ret = i2c_master_transmit_receive(dev_handle, &reg_addr, 1,
                                                 buf, 10, 20);
    if (ret != ESP_OK) return ret;

    uint8_t gesture  = buf[0];
    uint8_t points   = buf[1];
    uint8_t event    = buf[2];
    uint16_t x = ((uint16_t)buf[3] << 8) | buf[4];
    uint16_t y = ((uint16_t)buf[6] << 8) | buf[7];

    data->pressed = (points > 0) && (event == 1 || event == 3);
    data->x = x;
    data->y = y;

    return ESP_OK;
}

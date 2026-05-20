#pragma once

#include "hal/gpio_types.h"

/* ================================================================
 * LCD - ST7789T3 (SPI2_HOST, 240x320)
 * ================================================================ */
#define PIN_LCD_SCLK       GPIO_NUM_39
#define PIN_LCD_MOSI       GPIO_NUM_38
#define PIN_LCD_MISO       GPIO_NUM_40
#define PIN_LCD_DC         GPIO_NUM_42
#define PIN_LCD_CS         GPIO_NUM_45
#define PIN_LCD_RST        GPIO_NUM_0
#define PIN_LCD_BACKLIGHT  GPIO_NUM_1

#define LCD_HOST           SPI2_HOST
#define LCD_PIXEL_CLOCK    (40 * 1000 * 1000)
#define LCD_H_RES          240
#define LCD_V_RES          320
#define LCD_COLOR_DEPTH    16

/* ================================================================
 * Touch - CST816D (I2C1)
 * ================================================================ */
#define PIN_TOUCH_SDA      GPIO_NUM_48
#define PIN_TOUCH_SCL      GPIO_NUM_47
#define PIN_TOUCH_INT      GPIO_NUM_46

#define TOUCH_I2C_PORT     I2C_NUM_1
#define TOUCH_I2C_ADDR     0x15
#define TOUCH_FREQ_HZ      100000

/* ================================================================
 * IMU - QMI8658 (shares I2C1 with touch)
 * ================================================================ */
#define PIN_IMU_INT        GPIO_NUM_3

/* ================================================================
 * Camera - OV5640/OV2640 (DVP 8-bit)
 * ================================================================ */
#define PIN_CAM_XCLK       GPIO_NUM_8
#define PIN_CAM_PCLK       GPIO_NUM_9
#define PIN_CAM_VSYNC      GPIO_NUM_6
#define PIN_CAM_HREF       GPIO_NUM_4
#define PIN_CAM_PWDN       GPIO_NUM_17
#define PIN_CAM_RESET      GPIO_NUM_NC

/* DVP Data D0-D7 (Y2-Y9) */
#define PIN_CAM_D0         GPIO_NUM_12
#define PIN_CAM_D1         GPIO_NUM_13
#define PIN_CAM_D2         GPIO_NUM_15
#define PIN_CAM_D3         GPIO_NUM_11
#define PIN_CAM_D4         GPIO_NUM_14
#define PIN_CAM_D5         GPIO_NUM_10
#define PIN_CAM_D6         GPIO_NUM_7
#define PIN_CAM_D7         GPIO_NUM_2

/* SCCB (camera I2C) - I2C0 */
#define PIN_CAM_SIOD       GPIO_NUM_21
#define PIN_CAM_SIOC       GPIO_NUM_16
#define CAM_SCCB_PORT      I2C_NUM_0
#define CAM_SCCB_FREQ_HZ   100000

/* Video preview settings */
#define CAM_VIDEO_WIDTH    240
#define CAM_VIDEO_HEIGHT   320
#define CAM_VIDEO_FPS      25

/* Photo capture settings */
#define CAM_PHOTO_WIDTH    2592
#define CAM_PHOTO_HEIGHT   1944
#define CAM_JPEG_QUALITY   80

/* Camera XCLK */
#define CAM_XCLK_FREQ_HZ   (20 * 1000 * 1000)

/* ================================================================
 * SD Card - SPI mode (shares SPI2_HOST with LCD)
 * ================================================================ */
#define PIN_SD_CS          GPIO_NUM_41
#define SD_MOUNT_POINT     "/sdcard"

/* ================================================================
 * LEDs
 * ================================================================ */
#define LED_COUNT          3
#define PIN_LED_0          GPIO_NUM_18
#define PIN_LED_1          GPIO_NUM_19
#define PIN_LED_2          GPIO_NUM_20

/* ================================================================
 * UART
 * ================================================================ */
#define PIN_UART_TX        GPIO_NUM_43
#define PIN_UART_RX        GPIO_NUM_44

/* ================================================================
 * Battery ADC
 * ================================================================ */
#define PIN_BATTERY_ADC    GPIO_NUM_5

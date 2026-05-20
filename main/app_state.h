#pragma once

#include <stdint.h>
#include <stdbool.h>

/* Camera mode */
typedef enum {
    CAM_MODE_VIDEO = 0,
    CAM_MODE_SWITCHING_TO_PHOTO,
    CAM_MODE_PHOTO_CAPTURE,
    CAM_MODE_SAVING_TO_SD,
    CAM_MODE_UPLOADING,
    CAM_MODE_SWITCHING_BACK,
} cam_mode_t;

/* Camera command queue messages */
typedef enum {
    CAM_CMD_CAPTURE_PHOTO = 0,
} cam_cmd_t;

/* LED command queue messages */
typedef struct {
    uint8_t led_index;  /* 0, 1, 2 */
    bool    state;      /* true = on, false = off */
} led_cmd_t;

/* Cloud event types */
typedef enum {
    CLOUD_EVENT_PHOTO_READY = 0,
    CLOUD_EVENT_UPLOAD_DONE,
    CLOUD_EVENT_UPLOAD_FAIL,
} cloud_event_t;

/* Event group bits */
#define BIT_WIFI_CONNECTED      (1 << 0)
#define BIT_SD_MOUNTED          (1 << 1)
#define BIT_CAMERA_READY        (1 << 2)
#define BIT_UPLOAD_COMPLETE     (1 << 3)

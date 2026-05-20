#include "cloud_task.h"
#include "app_state.h"
#include "led_control.h"
#include "esp_log.h"
#include "esp_http_client.h"
#include "mqtt_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "cJSON.h"
#include <string.h>

static const char *TAG = "cloud";

#define MQTT_BROKER_URI    CONFIG_MQTT_BROKER_URI
#define HTTP_UPLOAD_URL    CONFIG_CLOUD_UPLOAD_URL
#define DEVICE_ID          CONFIG_MQTT_DEVICE_ID

static QueueHandle_t led_cmd_q_local = NULL;
extern EventGroupHandle_t app_event_group;

/* MQTT event handler */
static void mqtt_event_handler(void *arg, esp_event_base_t base,
                                int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t evt = (esp_mqtt_event_handle_t)event_data;

    switch (event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT connected");
        esp_mqtt_client_subscribe(evt->client,
                                   "device/" DEVICE_ID "/led/control", 1);
        break;
    case MQTT_EVENT_DATA: {
        /* Parse LED command JSON: {"led":0,"state":1} */
        char topic[128];
        snprintf(topic, sizeof(topic), "device/%s/led/control", DEVICE_ID);
        if (strncmp(evt->topic, topic, evt->topic_len) == 0) {
            char *payload = strndup(evt->data, evt->data_len);
            cJSON *root = cJSON_Parse(payload);
            if (root) {
                cJSON *led_item = cJSON_GetObjectItem(root, "led");
                cJSON *state_item = cJSON_GetObjectItem(root, "state");
                if (cJSON_IsNumber(led_item) && cJSON_IsNumber(state_item)) {
                    led_cmd_t cmd = {
                        .led_index = (uint8_t)led_item->valueint,
                        .state = (state_item->valueint != 0),
                    };
                    xQueueSend(led_cmd_q_local, &cmd, 0);
                    ESP_LOGI(TAG, "LED cmd: led=%d state=%d",
                             cmd.led_index, cmd.state);
                }
                cJSON_Delete(root);
            }
            free(payload);
        }
        break;
    }
    default:
        break;
    }
}

/* HTTP upload task */
static void upload_photo(const char *filepath, const uint8_t *data, size_t len)
{
    ESP_LOGI(TAG, "Uploading %s (%zu bytes)...", filepath, len);

    esp_http_client_config_t http_cfg = {
        .url = HTTP_UPLOAD_URL,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 30000,
    };
    esp_http_client_handle_t client = esp_http_client_init(&http_cfg);
    esp_http_client_set_header(client, "Content-Type", "image/jpeg");
    esp_http_client_set_header(client, "X-Filename",
                                strrchr(filepath, '/') + 1);
    esp_http_client_set_post_field(client, (const char *)data, (int)len);

    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "Upload completed, HTTP %d", status);
        xEventGroupSetBits(app_event_group, BIT_UPLOAD_COMPLETE);
    } else {
        ESP_LOGE(TAG, "Upload failed: %s", esp_err_to_name(err));
    }
    esp_http_client_cleanup(client);
}

static void cloud_task(void *arg)
{
    /* Wait for WiFi */
    xEventGroupWaitBits(app_event_group, BIT_WIFI_CONNECTED,
                        pdFALSE, pdTRUE, portMAX_DELAY);

    /* MQTT client */
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
        .credentials.client_id = DEVICE_ID,
    };
    esp_mqtt_client_handle_t mqtt = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(mqtt, ESP_EVENT_ANY_ID,
                                    mqtt_event_handler, NULL);
    esp_mqtt_client_start(mqtt);

    /* Process LED commands */
    led_cmd_t led_cmd;
    while (1) {
        if (xQueueReceive(led_cmd_q_local, &led_cmd, pdMS_TO_TICKS(100))) {
            led_set(led_cmd.led_index, led_cmd.state);
        }
    }
}

esp_err_t cloud_init(QueueHandle_t led_cmd_q)
{
    led_cmd_q_local = led_cmd_q;
    xTaskCreatePinnedToCore(cloud_task, "cloud_task", 6144, NULL, 3,
                            NULL, 1);
    ESP_LOGI(TAG, "Cloud task started");
    return ESP_OK;
}

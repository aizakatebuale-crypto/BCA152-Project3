#include "influxdb_client.h"
#include "app_config.h"
#include "app_types.h"
#include "wifi_time.h"
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_log.h"

static const char *TAG = "INFLUX_CLIENT";

void influx_task(void *pvParameters)
{
    QueueHandle_t queue = (QueueHandle_t)pvParameters;
    sensor_record_t rec;
    char url[256];
    char auth_header[256];
    char payload[256];

    snprintf(url, sizeof(url), "%s/api/v2/write?org=%s&bucket=%s&precision=ns",
             INFLUXDB_URL, INFLUXDB_ORG, INFLUXDB_BUCKET);
    snprintf(auth_header, sizeof(auth_header), "Token %s", INFLUXDB_TOKEN);

    while (1) {
        if (xQueueReceive(queue, &rec, pdMS_TO_TICKS(CLOUD_UPLOAD_MS)) == pdTRUE && rec.valid) {
            if (!wifi_is_connected()) {
                ESP_LOGW(TAG, "Skipping upload; Wi-Fi offline");
                continue;
            }

            snprintf(payload, sizeof(payload),
                     "environment,room=%s temperature=%.2f,humidity=%.2f,motion=%ui,light_pct=%.2f,light_raw=%ui,rssi=%di %lld",
                     rec.room_id, rec.temperature_c, rec.humidity_pct,
                     rec.motion_detected, rec.light_pct, rec.light_raw_adc,
                     rec.wifi_rssi, rec.timestamp_ns);

            esp_http_client_config_t config = {
                .url = url,
                .method = HTTP_METHOD_POST,
                .crt_bundle_attach = esp_crt_bundle_attach,
                .timeout_ms = 5000,
            };

            esp_http_client_handle_t client = esp_http_client_init(&config);
            esp_http_client_set_header(client, "Authorization", auth_header);
            esp_http_client_set_header(client, "Content-Type", "text/plain; charset=utf-8");
            esp_http_client_set_post_field(client, payload, strlen(payload));

            esp_err_t err = esp_http_client_perform(client);
            if (err == ESP_OK) {
                int status = esp_http_client_get_status_code(client);
                ESP_LOGI(TAG, "InfluxDB write [%s] HTTP %d", rec.room_id, status);
            } else {
                ESP_LOGE(TAG, "InfluxDB write failed: %s", esp_err_to_name(err));
            }
            esp_http_client_cleanup(client);
        }
        vTaskDelay(pdMS_TO_TICKS(CLOUD_UPLOAD_MS));
    }
}
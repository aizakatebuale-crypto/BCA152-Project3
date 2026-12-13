#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "app_config.h"
#include "app_types.h"
#include "sensor_manager.h"
#include "wifi_time.h"
#include "influxdb_client.h"
#include "door_mqtt.h"

static const char *TAG = "MAIN";
QueueHandle_t xSensorQueue = NULL;

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_LOGI(TAG, "Booting Smart Home Node: [%s]", NODE_ROOM_ID);

    xSensorQueue = xQueueCreate(10, sizeof(sensor_record_t));
    configASSERT(xSensorQueue != NULL);

    wifi_time_init();
    sensor_manager_init();

    xTaskCreatePinnedToCore(sensor_task, "sensor_task", 4096, xSensorQueue, 5, NULL, 1);
    xTaskCreatePinnedToCore(influx_task, "influx_task", 6144, xSensorQueue, 4, NULL, 0);

#if ENABLE_DOOR_SERVO == 1
    ESP_LOGI(TAG, "Living room servo & MQTT subsystem enabled");
    door_mqtt_init_and_start();
#endif
}
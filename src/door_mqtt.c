#include "door_mqtt.h"
#include "app_config.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/timers.h"
#include "driver/ledc.h"
#include "mqtt_client.h"
#include "esp_log.h"

static const char *TAG = "DOOR_MQTT";

#define SERVO_GPIO          GPIO_NUM_18
#define SERVO_LOCKED_DUTY   410  // ~1.0 ms pulse (0 deg) at 13-bit 50 Hz
#define SERVO_UNLOCKED_DUTY 819  // ~2.0 ms pulse (90 deg) at 13-bit 50 Hz

static TimerHandle_t xAutoLockTimer = NULL;

static void servo_set_duty(uint32_t duty)
{
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

static void auto_lock_timer_cb(TimerHandle_t xTimer)
{
    ESP_LOGI(TAG, "Auto-lock timer expired -> Returning servo to LOCKED position");
    servo_set_duty(SERVO_LOCKED_DUTY);
}

static void servo_pwm_init(void)
{
    ledc_timer_config_t timer_conf = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_13_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 50,
        .clk_cfg = LEDC_AUTO_CLK
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer_conf));

    ledc_channel_config_t ch_conf = {
        .gpio_num = SERVO_GPIO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = SERVO_LOCKED_DUTY,
        .hpoint = 0
    };
    ESP_ERROR_CHECK(ledc_channel_config(&ch_conf));
}

static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT connected; subscribing to %s", MQTT_DOOR_TOPIC);
        esp_mqtt_client_subscribe(event->client, MQTT_DOOR_TOPIC, 1);
        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGW(TAG, "MQTT disconnected; client will auto-reconnect and resubscribe");
        break;
    case MQTT_EVENT_DATA:
        if (event->topic_len != strlen(MQTT_DOOR_TOPIC) ||
            strncmp(event->topic, MQTT_DOOR_TOPIC, event->topic_len) != 0) {
            ESP_LOGW(TAG, "Ignored message on unexpected topic");
            break;
        }
        if (event->data_len == 6 && strncmp(event->data, "UNLOCK", 6) == 0) {
            ESP_LOGI(TAG, "Valid UNLOCK command received -> Unlocking door");
            servo_set_duty(SERVO_UNLOCKED_DUTY);
            xTimerReset(xAutoLockTimer, 0);
        } else if (event->data_len == 4 && strncmp(event->data, "LOCK", 4) == 0) {
            ESP_LOGI(TAG, "Valid LOCK command received -> Locking door immediately");
            xTimerStop(xAutoLockTimer, 0);
            servo_set_duty(SERVO_LOCKED_DUTY);
        } else {
            ESP_LOGW(TAG, "Rejected malformed/unsupported payload: %.*s", event->data_len, event->data);
        }
        break;
    default:
        break;
    }
}

void door_mqtt_init_and_start(void)
{
    servo_pwm_init();
    xAutoLockTimer = xTimerCreate("AutoLockTimer", pdMS_TO_TICKS(DOOR_AUTO_LOCK_MS), pdFALSE, NULL, auto_lock_timer_cb);

    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
        .credentials.username = MQTT_USERNAME,
        .credentials.authentication.password = MQTT_PASSWORD,
    };

    esp_mqtt_client_handle_t client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(client);
}
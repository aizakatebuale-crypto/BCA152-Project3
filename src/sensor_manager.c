#include "sensor_manager.h"
#include "app_config.h"
#include "app_types.h"
#include "wifi_time.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "esp_rom_sys.h"

static const char *TAG = "SENSOR_MGR";

// Safe non-strapping ESP32 GPIOs
#define DHT22_GPIO      GPIO_NUM_4
#define PIR_GPIO        GPIO_NUM_27
#define LDR_ADC_CHANNEL ADC_CHANNEL_6 // GPIO34 (ADC1_CH6 - Wi-Fi safe)

static adc_oneshot_unit_handle_t adc1_handle;

void sensor_manager_init(void)
{
    gpio_config_t pir_cfg = {
        .pin_bit_mask = (1ULL << PIR_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    ESP_ERROR_CHECK(gpio_config(&pir_cfg));

    adc_oneshot_unit_init_cfg_t init_cfg = {
        .unit_id = ADC_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_cfg, &adc1_handle));

    adc_oneshot_chan_cfg_t chan_cfg = {
        .bitwidth = ADC_BITWIDTH_12,
        .atten = ADC_ATTEN_DB_12,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, LDR_ADC_CHANNEL, &chan_cfg));
}

// Single-wire DHT22 bit-bang read with checksum validation
static bool dht22_read_validated(float *out_temp, float *out_hum)
{
    uint8_t data[5] = {0};

    gpio_set_direction(DHT22_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(DHT22_GPIO, 0);
    esp_rom_delay_us(1200);
    gpio_set_level(DHT22_GPIO, 1);
    esp_rom_delay_us(30);
    gpio_set_direction(DHT22_GPIO, GPIO_MODE_INPUT);

    int timeout = 0;
    while (gpio_get_level(DHT22_GPIO) == 1) { if (++timeout > 100) return false; esp_rom_delay_us(1); }
    timeout = 0;
    while (gpio_get_level(DHT22_GPIO) == 0) { if (++timeout > 100) return false; esp_rom_delay_us(1); }
    timeout = 0;
    while (gpio_get_level(DHT22_GPIO) == 1) { if (++timeout > 100) return false; esp_rom_delay_us(1); }

    for (int i = 0; i < 40; i++) {
        timeout = 0;
        while (gpio_get_level(DHT22_GPIO) == 0) { if (++timeout > 100) return false; esp_rom_delay_us(1); }
        int high_us = 0;
        while (gpio_get_level(DHT22_GPIO) == 1) {
            if (++high_us > 100) return false;
            esp_rom_delay_us(1);
        }
        data[i / 8] <<= 1;
        if (high_us > 40) data[i / 8] |= 1;
    }

    uint8_t checksum = (uint8_t)(data[0] + data[1] + data[2] + data[3]);
    if (checksum != data[4]) {
        return false;
    }

    *out_hum = ((data[0] << 8) | data[1]) * 0.1f;
    int16_t raw_temp = ((data[2] & 0x7F) << 8) | data[3];
    *out_temp = raw_temp * 0.1f;
    if (data[2] & 0x80) *out_temp = -(*out_temp);

    return (*out_temp >= -40.0f && *out_temp <= 80.0f && *out_hum >= 0.0f && *out_hum <= 100.0f);
}

void sensor_task(void *pvParameters)
{
    QueueHandle_t queue = (QueueHandle_t)pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();

    while (1) {
        sensor_record_t rec = {
            .room_id = NODE_ROOM_ID,
            .valid = false
        };

        float temp = 0.0f, hum = 0.0f;
        if (!dht22_read_validated(&temp, &hum)) {
            ESP_LOGW(TAG, "[%s] Rejected invalid DHT22 read (checksum/timeout)", NODE_ROOM_ID);
            vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(1000));
            continue;
        }

        int raw_adc = 0;
        adc_oneshot_read(adc1_handle, LDR_ADC_CHANNEL, &raw_adc);

        rec.temperature_c = temp;
        rec.humidity_pct = hum;
        rec.motion_detected = (uint8_t)gpio_get_level(PIR_GPIO);
        rec.light_raw_adc = (uint16_t)raw_adc;
        rec.light_pct = (raw_adc / 4095.0f) * 100.0f;
        rec.wifi_rssi = wifi_get_rssi();
        rec.timestamp_ns = time_get_unix_ns();
        rec.valid = true;

        ESP_LOGI(TAG, "[%s] T=%.1fC H=%.1f%% Motion=%u Light=%.1f%%",
                 rec.room_id, rec.temperature_c, rec.humidity_pct, rec.motion_detected, rec.light_pct);

        if (xQueueSend(queue, &rec, 0) != pdTRUE) {
            sensor_record_t dropped;
            xQueueReceive(queue, &dropped, 0);
            xQueueSend(queue, &rec, 0);
        }

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(1000));
    }
}
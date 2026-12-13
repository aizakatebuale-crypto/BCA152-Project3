#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

void sensor_manager_init(void);
void sensor_task(void *pvParameters);
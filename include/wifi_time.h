#pragma once
#include <stdbool.h>
#include <stdint.h>

void wifi_time_init(void);
bool wifi_is_connected(void);
int8_t wifi_get_rssi(void);
int64_t time_get_unix_ns(void);
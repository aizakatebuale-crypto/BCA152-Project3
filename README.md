# BCA152 Project No. 3 — Smart Home Logging, Monitoring, and Remote Control Using ESP32

A four-node IoT environmental monitoring and remote door-lock simulation system built with **Visual Studio Code**, **PlatformIO**, native **ESP-IDF (C)**, and **FreeRTOS**.

## Project Objectives
* Deploy four independent ESP32 nodes representing the **Kitchen**, **Bathroom**, **Bedroom**, and **Living Room**.
* Collect **temperature (°C)**, **relative humidity (%)**, **motion state (0/1)**, and **ambient light level** every ~1 second and log timestamped records to **InfluxDB**.
* Visualize real-time and historical multi-room trends with threshold alerts on **Grafana**.
* Control a simulated main-door servo lock on the **Living Room** node via validated **MQTT** commands without interrupting sensor acquisition.

## Hardware Bill of Materials (Minimum Requirements)
| Room / Node | ESP32 Board | DHT22 | PIR Motion | LDR Module | Servo Motor |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Kitchen** | 1 | 1 | 1 | 1 | 0 |
| **Bathroom** | 1 | 1 | 1 | 1 | 0 |
| **Bedroom** | 1 | 1 | 1 | 1 | 0 |
| **Living Room** | 1 | 1 | 1 | 1 | 1 |
| **Total** | **4** | **4** | **4** | **4** | **1** |

*Additional hardware:* USB data cables, breadboards, jumper wires, 3.3 V sensor power, and an external regulated **5 V power supply** (with common ground) for the Living Room servo motor.

## System Architecture & FreeRTOS Design
Each node runs modular native ESP-IDF tasks synchronized via FreeRTOS queues, event groups, and software timers:

| Task Name | Core | Priority | Stack | Period / Trigger | Responsibility |
| :--- | :---: | :---: | :---: | :--- | :--- |
| `sensor_task` | 1 | 5 | 4096 B | Periodic (~1000 ms) | Reads DHT22, PIR, and ADC1 LDR; validates readings and pushes to `xSensorQueue`. |
| `influx_task` | 0 | 4 | 6144 B | Queue / Configurable (e.g., 5 s) | Dequeues validated samples, formats InfluxDB Line Protocol with SNTP timestamps, and sends via HTTP/TLS. |
| `mqtt_servo_task` *(Living Room)* | 0 | 5 | 4096 B | Event-driven (MQTT RX) | Validates JSON/string door commands, actuates LEDC PWM servo to unlock, and uses a non-blocking timer to auto-relock. |

## Setup, Build & Flash Instructions
1. **Configure Credentials (Never commit `include/app_config.h`):**
   Copy `include/app_config.example.h` to `include/app_config.h` and set `NODE_ROOM_ID` (`"kitchen"`, `"bathroom"`, `"bedroom"`, or `"living_room"`), `ENABLE_DOOR_SERVO` (`1` only for living room), Wi-Fi SSID/password, InfluxDB URL/token/bucket, and MQTT broker details.
2. **Build Firmware:**
   `pio run`
3. **Flash & Monitor:**
   `pio run --target upload --target monitor`

## Additional Documentation
* **Wiring & Pinout:** `hardware/wiring_and_pinout.md`
* **InfluxDB & Grafana:** `cloud/influxdb_schema.md` and `cloud/grafana_dashboard.json`
* **Acceptance Test Report & Media:** `docs/test_report.md` and `docs/media/`
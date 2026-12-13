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

## Hardware Wiring & Per-Node Pin Allocation
All four nodes share the exact same sensor pin assignments so the firmware remains modular and reproducible across boards. Only the **Living Room** node connects the servo motor on `GPIO18`.

| Component | Module Pin | ESP32 Pin | Electrical & Interfacing Notes |
| :--- | :--- | :---: | :--- |
| **DHT22 (Temp & Humidity)** | `VCC` | `3V3` | Powered at 3.3 V to ensure 3.3 V safe GPIO logic levels. |
| | `GND` | `GND` | Common ground. |
| | `DATA` | `GPIO4` | Connect a **4.7 kΩ – 10 kΩ pull-up resistor** between `DATA` and `3V3` if not built into the module. |
| **PIR Motion Sensor** | `VCC` | `3V3` / `VIN` | Verify module regulator; signal output must be 3.3 V logic-compatible. |
| | `GND` | `GND` | Common ground. |
| | `OUT` | `GPIO27` | Digital input (`1` = motion detected, `0` = clear) with internal pull-down enabled. |
| **LDR Light Module** | `VCC` | `3V3` | Powered at 3.3 V so analog output stays within 0–3.3 V ADC range. |
| | `GND` | `GND` | Common ground. |
| | `AO` | `GPIO34` (`ADC1_CH6`) | Uses **ADC1** (input-only pin) because ADC2 cannot be used simultaneously with Wi-Fi. |
| **Servo Motor** *(Living Room ONLY)* | `VCC` (Red) | External `5V` | Powered by a dedicated external **5 V supply** (do not overload the ESP32 `3V3` pin). |
| | `GND` (Brown/Black) | `GND` + Ext `GND` | **Common ground** required between the external 5 V supply and ESP32 `GND`. |
| | `PWM` (Orange/Yellow) | `GPIO18` | 50 Hz LEDC PWM signal (`~1.0 ms` locked, `~2.0 ms` unlocked). |

## System Architecture & FreeRTOS Design
Each node runs modular native ESP-IDF tasks synchronized via FreeRTOS queues, event groups, and software timers:

| Task Name | Core | Priority | Stack | Period / Trigger | Responsibility |
| :--- | :---: | :---: | :---: | :--- | :--- |
| `sensor_task` | 1 | 5 | 4096 B | Periodic (~1000 ms) | Reads DHT22, PIR, and ADC1 LDR; validates readings and pushes to `xSensorQueue`. |
| `influx_task` | 0 | 4 | 6144 B | Queue / Configurable (5 s) | Dequeues validated samples, formats InfluxDB Line Protocol with SNTP timestamps, and sends via HTTP/TLS. |
| `mqtt_servo_task` *(Living Room)* | 0 | 5 | 4096 B | Event-driven (MQTT RX) | Validates door commands (`UNLOCK` / `LOCK`), actuates LEDC PWM servo, and uses a non-blocking timer to auto-relock. |

## Setup, Build & Flash Instructions
1. **Configure Credentials (Never commit `include/app_config.h`):**
   Copy `include/app_config.example.h` to `include/app_config.h` and set `NODE_ROOM_ID` (`"kitchen"`, `"bathroom"`, `"bedroom"`, or `"living_room"`), `ENABLE_DOOR_SERVO` (`1` only for living room), Wi-Fi SSID/password, InfluxDB URL/token/bucket, and MQTT broker details.
2. **Build Firmware:**
       pio run
3. **Flash & Monitor:**
       pio run --target upload --target monitor

## Additional Documentation
* **Detailed Wiring Notes:** `hardware/wiring_and_pinout.md`
* **InfluxDB & Grafana:** `cloud/influxdb_schema.md` and `cloud/grafana_dashboard.json`
* **Acceptance Test Report & Media:** `docs/test_report.md` and `docs/media/`
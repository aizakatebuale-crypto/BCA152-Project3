# Project 3 Acceptance Test Report & Integrated Run Log

## 1. Acceptance Criteria Verification
| Test Case | Status | Evidence / Observations |
| :--- | :---: | :--- |
| **Node identification** | [ ] Pass | Distinct `room` tags (`kitchen`, `bathroom`, `bedroom`, `living_room`) verified in InfluxDB. |
| **Sensor operation** | [ ] Pass | Temperature, humidity, PIR motion, and LDR changes verified in serial logs. |
| **Data logging** | [ ] Pass | Timestamped records arriving continuously from all 4 boards. |
| **Dashboard & Alert** | [ ] Pass | Grafana panels display live multi-room trends; threshold alert tested. |
| **Remote actuation** | [ ] Pass | `UNLOCK` moves servo and auto-relocks after 5 s; invalid payloads ignored. |
| **RTOS operation** | [ ] Pass | `sensor_task` maintains 1 s interval during MQTT events. |
| **Fault recovery** | [ ] Pass | Wi-Fi/MQTT disconnect logged and recovered automatically without manual reset. |

## 2. Five-Minute Concurrent Run Log
* **Start Time:** `[YYYY-MM-DD HH:MM:SS]`
* **End Time:** `[YYYY-MM-DD HH:MM:SS]`
* **Dropped / Invalid Readings:** `[Record count & observations]`
* **Demonstration Video Link:** `[Insert Google Drive / YouTube unlisted link here]`
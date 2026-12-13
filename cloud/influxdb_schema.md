# InfluxDB Data Schema & Retention Policy

* **Bucket:** `smart_home` (Retention: 30 days)
* **Measurement:** `environment`
* **Tags:**
  * `room`: `kitchen` | `bathroom` | `bedroom` | `living_room`
* **Fields:**
  * `temperature` (float, °C)
  * `humidity` (float, %)
  * `motion` (integer, `0` = clear, `1` = detected)
  * `light_pct` (float, %)
  * `light_raw` (integer, 0–4095)
  * `rssi` (integer, dBm Wi-Fi signal diagnostic)
* **Timestamp:** Nanosecond Unix epoch synchronized via SNTP (`pool.ntp.org`).
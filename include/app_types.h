#pragma once

// Node Identity: "kitchen", "bathroom", "bedroom", or "living_room"
#define NODE_ROOM_ID        "living_room"
// Set to 1 ONLY for the living_room node; 0 for kitchen, bathroom, bedroom
#define ENABLE_DOOR_SERVO   1

// Wi-Fi Configuration
#define WIFI_SSID           "YOUR_WIFI_SSID"
#define WIFI_PASS           "YOUR_WIFI_PASSWORD"

// InfluxDB v2 Configuration
#define INFLUXDB_URL        "https://your-influxdb-host:8086"
#define INFLUXDB_ORG        "YOUR_INFLUX_ORG"
#define INFLUXDB_BUCKET     "smart_home"
#define INFLUXDB_TOKEN      "YOUR_INFLUXDB_WRITE_TOKEN"
#define CLOUD_UPLOAD_MS     5000

// MQTT Configuration (Living Room Door Control)
#define MQTT_BROKER_URI     "mqtt://your-mqtt-broker:1883"
#define MQTT_USERNAME       "YOUR_MQTT_USER"
#define MQTT_PASSWORD       "YOUR_MQTT_PASS"
#define MQTT_DOOR_TOPIC     "msuiit/bca152/smarthome/living_room/door/cmd"
#define DOOR_AUTO_LOCK_MS   5000
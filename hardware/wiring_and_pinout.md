# Hardware Wiring & Per-Node Pin Allocation

## Pin Allocation Table (All 4 Nodes)
| Component | Pin / Signal | ESP32 GPIO | Electrical Notes |
| :--- | :--- | :---: | :--- |
| **DHT22** | VCC / GND / DATA | `GPIO4` | 3.3 V supply; 4.7 kΩ–10 kΩ pull-up resistor between DATA and 3.3 V. |
| **PIR Sensor (HC-SR501)** | VCC / GND / OUT | `GPIO27` | Output is 3.3 V logic-high on motion; input configured with internal pull-down. |
| **LDR Module** | VCC / GND / AO | `GPIO34` (`ADC1_CH6`) | Powered at 3.3 V; uses ADC1 (compatible with active Wi-Fi). |
| **Servo Motor** *(Living Room ONLY)* | PWM Signal | `GPIO18` | 50 Hz LEDC PWM; powered by external **5 V supply** sharing **GND** with ESP32. |
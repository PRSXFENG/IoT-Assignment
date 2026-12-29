# NET 3054 - Server Room Environment Monitor (Theme 15)

This projects aims to monitor server room temperature, humidity, pressure, smoke, and flame conditions, log UTC readings to SQLite, display live metrics and alerts on Node-RED, and notifies a technician via an M5Stack Stick S3 pager over encrypted MQTT (mTLS on port 8883).

## Team Members
| Name | Student ID |
| :--- | :--- | :--- |
| `Aidan Teh Boon Hong` | `23090319` |
| `Chin Haan Sen` | `23062292` |
| `Choo Ting Feng` | `23064140` |
| `Vallen Cheong Chi Hin` | `23068794` |

## Repository Structure
- `esp32-s3-sensor/`: ESP32-S3 hardware pin notes (`details.txt`); firmware WIP
- `node-red/`: Node-RED flows and dashboard (WIP)
- `sticks3/`: M5Stack Stick S3 pager firmware (WIP)
- `database/`: SQLite schema (`schema.sql`, WIP)
- `.gitignore`: Excludes secrets, certificates, keys, and local databases

## Hardware & Pin Mapping (ESP32-S3)
- **Bosch BME280** (Temperature, Humidity, Pressure, I2C): Pin 8 (SDA), Pin 9 (SCL)
- **SSD1306 OLED Display** (I2C): shared bus on Pin 8 (SDA), Pin 9 (SCL)
- **MQ-2 Smoke Sensor**: Pin 40
- **Flame / IR Sensor**: Pin 4

## MQTT Topics & Payload Format
Initial test topic verified locally against Mosquitto on port `1883` (plaintext, local testing only):
- `serverroom/esp32-01/telemetry`: draft JSON telemetry payload (`device_id`, `seq`, `temp_c`, `hum_pct`, `pres_hpa`, `smoke`, `flame`, `warming_up`)

## Setup & Running Locally / on Raspberry Pi
- Local Mosquitto broker test verified on port `1883` (development only; final system will use mTLS on port `8883`).
- Node-RED, SQLite setup, Raspberry Pi deployment, and microcontroller flashing steps: WIP.

## Secrets & Security Notice
Passwords, Wi-Fi credentials, TLS certificates (`.crt`), private keys (`.key`), and SQLite databases (`.db`) are intentionally excluded via `.gitignore` and must never be committed to this repository. Certificates are to be distributed via other devices (USB/SCP).

## Open-Source Libraries & Credits
- **Eclipse Mosquitto**: MQTT broker
- Additional Node-RED and Arduino libraries: WIP
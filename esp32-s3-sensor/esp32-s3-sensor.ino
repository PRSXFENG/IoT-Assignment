/*
 * Prerequisites (Arduino IDE):
 * Board Manager: install "esp32" by Espressif Systems
 * Library Manager: install "PubSubClient" by Nick O'Leary
 * Config: copy "secrets.h.example" to "secrets.h" in this folder and fill in credentials
 * Upload settings: select your ESP32-S3 board | Serial Monitor: 115200 baud
 */

#include <WiFi.h> // Arduino IDE board package in the ESP32; ignore
#include <PubSubClient.h> // Need to install PubSubClient in Arduino IDE first
#include <time.h> // Same as above
#include "secrets.h" // File not included for security reasons, must manually recreate

WiFiClient espClient;
PubSubClient mqtt(espClient);

const char* DEVICE_ID       = "esp32-01";
const char* TELEMETRY_TOPIC = "serverroom/esp32-01/telemetry";

const unsigned long SEND_INTERVAL_MS   = 5000;  // Publish every 5 seconds
const unsigned long MQTT_RETRY_MS      = 3000;  // Retry MQTT every 3 seconds
const unsigned long MQ2_MAX_WARMUP_MS  = 120000; // Max warm-up time for smoke sensor should be 2 mins
const int           MQ2_CLEAR_REQUIRED = 2;     // Only exit warm-up once smoke sensor stops giving bouncing/flip-flop readings

unsigned long lastSend      = 0;
unsigned long lastMqttRetry = 0;
unsigned long seq           = 0;

bool warmingUp     = true;
int  mq2ClearCount = 0;

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 15000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi connected! ESP32 IP: ");
    Serial.println(WiFi.localIP());
    // Start UTC sync in the background (non-blocking if router has no internet)
    configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  } else {
    Serial.println("Wi-Fi failed. Check SSID, password, and whether it is on a 2.4 GHz band.");
  }
}

void tryConnectMQTT() {
  if (mqtt.connected()) return;
  if (lastMqttRetry != 0 && millis() - lastMqttRetry < MQTT_RETRY_MS) return;
  lastMqttRetry = millis();

  Serial.print("Connecting to MQTT broker ");
  Serial.print(MQTT_BROKER);
  Serial.print(":");
  Serial.print(MQTT_PORT);
  Serial.print(" ... ");

  if (mqtt.connect(DEVICE_ID)) {
    Serial.println("Connected!");
  } else {
    Serial.print("Failed, rc=");
    Serial.print(mqtt.state());
    Serial.println(" - retrying in 3s");
  }
}

void getUtcTimestamp(char* buffer, size_t len) {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 100) && (timeinfo.tm_year + 1900) >= 2024) {
    strftime(buffer, len, "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
  } else {
    // Fallback if local router has no internet / NTP has not synced yet
    snprintf(buffer, len, "1970-01-01T00:00:00Z");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== ESP32-S3 Server Room Telemetry Test ===");

  connectWiFi();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setBufferSize(512); // Prevent default 256-byte buffer truncation
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
    delay(1000);
    return;
  }

  if (!mqtt.connected()) {
    tryConnectMQTT();
    return;
  }

  mqtt.loop();

  if (lastSend == 0 || millis() - lastSend >= SEND_INTERVAL_MS) {
    lastSend = millis();
    seq++;

    char capturedUtc[25];
    getUtcTimestamp(capturedUtc, sizeof(capturedUtc));

    // Dummy readings for connectivity testing
    // Replace these with real readings later:
    // BME280 (GPIO 8 SDA / GPIO 9 SCL), MQ-2 DO (GPIO 40), Flame (GPIO 4)
    float tempC    = 24.0 + (seq % 5) * 0.2;
    float humPct   = 50.0 + (seq % 4) * 0.5;
    float presHpa  = 1012.3;
    bool  rawSmoke = false; // Need to check whether smoke module reads as high or low when active and detecting smoke
    bool  flame    = false;

    // Smoke sensor needs time to warm-up; wait for consecutive 'false' reads, with 2-min safety timeout
    if (warmingUp) {
      if (!rawSmoke) {
        mq2ClearCount++;
      } else {
        mq2ClearCount = 0; // Reset if the pin flickers back to true while settling
      }

      if (mq2ClearCount >= MQ2_CLEAR_REQUIRED || millis() >= MQ2_MAX_WARMUP_MS) {
        warmingUp = false; // One-way latch so that it stays armed until reboot
        Serial.println(mq2ClearCount >= MQ2_CLEAR_REQUIRED
          ? "Smoke sensor warm-up complete."
          : "Smoke sensor max warm-up time reached, arming anyway to avoid silent failure.");
      }
    }

    bool smoke = warmingUp ? false : rawSmoke;

    char payload[256];
    snprintf(
      payload, sizeof(payload),
      "{\"device_id\":\"%s\",\"seq\":%lu,\"captured_utc\":\"%s\",\"temp_c\":%.1f,\"hum_pct\":%.1f,\"pres_hpa\":%.1f,\"smoke\":%s,\"flame\":%s,\"warming_up\":%s}",
      DEVICE_ID, seq, capturedUtc, tempC, humPct, presHpa,
      smoke ? "true" : "false",
      flame ? "true" : "false",
      warmingUp ? "true" : "false"
    );

    bool ok = mqtt.publish(TELEMETRY_TOPIC, payload);
    Serial.print(ok ? "Published: " : "Publish FAILED: ");
    Serial.println(payload);
  }
}
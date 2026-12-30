#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BME280.h>

// --- Pin Assignments ---
#define I2C_SDA       8
#define I2C_SCL       9
#define MQ2_DO_PIN    40
#define FLAME_DO_PIN  4

// --- OLED Config ---
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_ADDR     0x3C

const bool MQ2_ACTIVE_LOW   = true;
const bool FLAME_ACTIVE_LOW = true;
const unsigned long FLAME_HOLD_MS = 1500; // Keep ALERT visible for 1.5s after last pulse

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Adafruit_BME280 bme;

bool oledOk = false;
bool bmeOk  = false;

volatile uint32_t flamePulseCount = 0;
uint32_t lastSeenPulses = 0;
unsigned long lastFlameTriggerMs = 0;
unsigned long lastRefreshMs = 0;

void IRAM_ATTR onFlamePulse() {
  flamePulseCount++;
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  pinMode(MQ2_DO_PIN, INPUT);
  pinMode(FLAME_DO_PIN, INPUT_PULLUP); // Safe for open-collector LM393 outputs
  attachInterrupt(digitalPinToInterrupt(FLAME_DO_PIN), onFlamePulse,
                  FLAME_ACTIVE_LOW ? FALLING : RISING);

  Wire.begin(I2C_SDA, I2C_SCL);

  oledOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (oledOk) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("ESP32-S3 Test Run");
    display.display();
  }

  bmeOk = bme.begin(0x76, &Wire) || bme.begin(0x77, &Wire);
}

void loop() {
  unsigned long now = millis();

  // Check both interrupt pulse counter (catches IR remotes) and steady state (catches real flame)
  uint32_t pulses = flamePulseCount;
  int flameRaw = digitalRead(FLAME_DO_PIN);
  bool flameSteady = FLAME_ACTIVE_LOW ? (flameRaw == LOW) : (flameRaw == HIGH);

  if (pulses != lastSeenPulses || flameSteady) {
    lastSeenPulses = pulses;
    lastFlameTriggerMs = now;
  }

  bool flameDetected = (lastFlameTriggerMs != 0) && ((now - lastFlameTriggerMs) < FLAME_HOLD_MS);

  // Refresh Serial & OLED every 250 ms without blocking
  if (now - lastRefreshMs >= 250) {
    lastRefreshMs = now;

    float tempC = NAN, hum = NAN, presHpa = NAN;
    if (bmeOk) {
      tempC   = bme.readTemperature();
      hum     = bme.readHumidity();
      presHpa = bme.readPressure() / 100.0F;
    }

    int mq2Raw = digitalRead(MQ2_DO_PIN);
    bool smokeDetected = MQ2_ACTIVE_LOW ? (mq2Raw == LOW) : (mq2Raw == HIGH);

    Serial.printf("BME: %.1fC %.0f%% %.1fhPa || MQ2: %s(%d) || FLAME: %s(raw=%d, pulses=%lu)\n",
                  tempC, hum, presHpa,
                  smokeDetected ? "SMOKE!" : "clear", mq2Raw,
                  flameDetected ? "FLAME!" : "clear", flameRaw,
                  (unsigned long)pulses);

    if (oledOk) {
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("ESP32-S3 SENSOR TEST");
      display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

      display.setCursor(0, 16);
      if (bmeOk) {
        display.printf("T: %.1fC  H: %.0f%%\n", tempC, hum);
        display.printf("P: %.1f hPa\n", presHpa);
      } else {
        display.println("BME280: NOT FOUND\n");
      }

      display.setCursor(0, 40);
      display.printf("MQ-2  (40): %s\n", smokeDetected ? "ALERT!" : "OK");
      display.printf("FLAME  (4): %s\n", flameDetected ? "ALERT!" : "OK");
      display.display();
    }
  }
}
/*
 * ESP32-C6-DevKitC-1 Self-Diagnostic
 *
 * The onboard LED is a WS2812 RGB LED on GPIO8.
 * It CANNOT be driven with digitalWrite() — it requires the NeoPixel protocol.
 *
 * Install: Adafruit NeoPixel library (Sketch > Include Library > Manage Libraries)
 */

#include <WiFi.h>
#include <Adafruit_NeoPixel.h>

#define LED_PIN     8   // WS2812 data pin — confirmed for ESP32-C6-DevKitC-1
#define LED_COUNT   1   // one onboard LED

Adafruit_NeoPixel led(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

// ── Helpers ───────────────────────────────────────────────────────────────────
void setLED(uint8_t r, uint8_t g, uint8_t b) {
  led.setPixelColor(0, led.Color(r, g, b));
  led.show();
}

void ledOff() { setLED(0, 0, 0); }

void blinkLED(uint8_t r, uint8_t g, uint8_t b, int times, int onMs = 200, int offMs = 200) {
  for (int i = 0; i < times; i++) {
    setLED(r, g, b);
    delay(onMs);
    ledOff();
    delay(offMs);
  }
}

String formatUptime(unsigned long ms) {
  unsigned long secs = ms / 1000;
  unsigned long mins = secs / 60;
  secs %= 60;
  char buf[16];
  snprintf(buf, sizeof(buf), "%02lu:%02lu", mins, secs);
  return String(buf);
}

// ── setup() ───────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(1000);

  // ── LED init ──────────────────────────────────────────────────────────────
  led.begin();
  led.setBrightness(80);   // 0-255; keep moderate to avoid eye-strain
  ledOff();

  // ── 1. Serial / chip info ─────────────────────────────────────────────────
  Serial.println("\n╔══════════════════════════════════════╗");
  Serial.println("║  ESP32-C6 Self-Diagnostic            ║");
  Serial.println("╚══════════════════════════════════════╝");
  Serial.printf("  SDK version   : %s\n", ESP.getSdkVersion());
  Serial.printf("  CPU frequency : %u MHz\n", ESP.getCpuFreqMHz());
  Serial.printf("  Flash size    : %u bytes\n", ESP.getFlashChipSize());
  Serial.printf("  Free heap     : %u bytes\n", ESP.getFreeHeap());
  Serial.printf("  Chip ID (MAC) : %llX\n\n", ESP.getEfuseMac());

  // ── 2. LED — 3 white blinks confirm WS2812 + GPIO8 working ───────────────
  Serial.println("[LED] Blinking 3x white ...");
  blinkLED(255, 255, 255, 3);
  Serial.println("[LED] OK");

  // ── 3. Wi-Fi radio — scan only, no credentials needed ────────────────────
  Serial.println("\n[WiFi] Starting passive scan ...");
  setLED(0, 0, 50);   // dim blue while scanning
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);

  int nets = WiFi.scanNetworks(false, true);
  ledOff();

  if (nets == WIFI_SCAN_FAILED) {
    Serial.println("[WiFi] FAIL — scan returned error");
    blinkLED(255, 0, 0, 5, 100, 100);   // rapid red blinks = WiFi fault
  } else {
    Serial.printf("[WiFi] Radio OK — %d network(s) visible\n", nets);
    for (int i = 0; i < min(nets, 5); i++) {
      Serial.printf("       %2d. %-28s  RSSI %4d dBm  ch %d\n",
                    i + 1,
                    WiFi.SSID(i).c_str(),
                    WiFi.RSSI(i),
                    WiFi.channel(i));
    }
    blinkLED(0, 255, 0, 3);   // green blinks = WiFi OK
  }

  WiFi.scanDelete();
  WiFi.mode(WIFI_OFF);

  Serial.println("\n[INIT] Setup complete — entering diagnostic loop\n");
}

// ── loop() ────────────────────────────────────────────────────────────────────
// Heartbeat: colour shifts with temperature so you can see the sensor working
static bool ledOn = false;

void loop() {
  // ── Internal temperature sensor ───────────────────────────────────────────
  float tempC = temperatureRead();
  float tempF = tempC * 9.0f / 5.0f + 32.0f;

  // ── Heartbeat LED: cool blue below 60 °C, shifts toward red above ─────────
  ledOn = !ledOn;
  if (ledOn) {
    uint8_t heat = (uint8_t)constrain((tempC - 40) * 6, 0, 255);
    setLED(heat, 0, 255 - heat);   // blue → red as temp rises
  } else {
    ledOff();
  }

  // ── Serial report ─────────────────────────────────────────────────────────
  Serial.printf("[%s] Temp: %.1f C / %.1f F   Heap: %u B   LED: %s\n",
                formatUptime(millis()).c_str(),
                tempC, tempF,
                ESP.getFreeHeap(),
                ledOn ? "ON" : "off");

  delay(3000);
}
/*
  Responsive ESP32 Fall Detector (MPU6050) + Buzzer + Reset Button + Telegram (queued)
  - non-blocking main loop for fast response
  - WIFI reconnects happen in background (non-blocking)
  - Telegram messages are queued and sent when WiFi is available
  - SDA=21, SCL=22, Buzzer=19, Reset Button=13 (to GND using INPUT_PULLUP)
*/

#include <Wire.h>
#include "MPU6050.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

#define SDA_PIN     21
#define SCL_PIN     22
#define BUZZER_PIN  19
#define RESET_PIN   13

// ---- WiFi / Telegram (replace) ----
const char* WIFI_SSID = "WIFI-SSID";
const char* WIFI_PASS = "WIFI PASSWORD";
String BOT_TOKEN = "BOT_TOKEN_HERE";
String CHAT_ID   = "CHAT_ID_HERE";

WiFiClientSecure client;
MPU6050 mpu;

// ---- detection parameters ----
const float FREEFALL_THRESHOLD = 0.6f;
const float IMPACT_THRESHOLD   = 2.0f;
const unsigned long IMPACT_TIMEOUT_MS = 1500UL;

bool freefallDetected = false;
unsigned long freefallAt = 0;

bool alarmActive = false;

// ---- button debounce ----
unsigned long lastBtnTime = 0;
const unsigned long DEBOUNCE_MS = 150UL;

// ---- wifi reconnect/backoff ----
unsigned long lastWifiTry = 0;
const unsigned long WIFI_RETRY_INTERVAL = 5000UL; // try reconnect every 5s

// ---- telegram queue ----
String pendingMessage = "";
bool havePendingMessage = false;
unsigned long lastTelegramAttempt = 0;
const unsigned long TELEGRAM_RETRY_INTERVAL = 5000UL; // try every 5s

// helper: URL-encode
String urlEncode(const String &s) {
  String out = "";
  char hex[] = "0123456789ABCDEF";
  for (size_t i = 0; i < s.length(); ++i) {
    char c = s[i];
    if ((c >= '0' && c <= '9') ||
        (c >= 'A' && c <= 'Z') ||
        (c >= 'a' && c <= 'z') ||
        c == '-' || c == '_' || c == '.' ) {
      out += c;
    } else if (c == ' ') {
      out += "%20";
    } else {
      out += '%';
      out += hex[(c >> 4) & 0xF];
      out += hex[c & 0xF];
    }
  }
  return out;
}

// queue message quickly (non-blocking)
void queueTelegram(const String &msg) {
  pendingMessage = msg;
  havePendingMessage = true;
  // do not try to send here — sending is handled by background sender
}

// background sender (non-blocking usage)
void trySendPendingTelegram() {
  if (!havePendingMessage) return;

  // only attempt periodically
  if (millis() - lastTelegramAttempt < TELEGRAM_RETRY_INTERVAL) return;
  lastTelegramAttempt = millis();

  if (WiFi.status() != WL_CONNECTED) {
    // not connected; will retry later
    return;
  }

  // send now (this call will block briefly during HTTP GET)
  client.setInsecure(); // convenience for testing
  HTTPClient http;
  String url = "https://api.telegram.org/bot" + BOT_TOKEN + "/sendMessage?chat_id=" + CHAT_ID + "&text=" + urlEncode(pendingMessage);

  if (!http.begin(client, url)) { // begin may fail quickly
    Serial.println("Telegram: http.begin failed");
    return;
  }

  int code = http.GET();
  Serial.printf("Telegram HTTP code: %d\n", code);
  http.end();

  if (code == 200) {
    havePendingMessage = false;
    pendingMessage = "";
  }
}

// non-blocking WiFi connect (attempts every WIFI_RETRY_INTERVAL)
void ensureWiFiConnected() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (millis() - lastWifiTry < WIFI_RETRY_INTERVAL) return;
  lastWifiTry = millis();
  Serial.println("Trying WiFi connect...");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  // do NOT block waiting for connection here — we just start attempt and return
}

// helper to immediately send (will queue if offline)
void alertFallNow(const String &text) {
  // immediate buzzer ON handled by caller
  // queue message
  queueTelegram(text);
  // also try sending right away (non-blocking guard inside)
  trySendPendingTelegram();
}

void setup() {
  Serial.begin(115200);
  delay(50);

  Wire.begin(SDA_PIN, SCL_PIN);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RESET_PIN, INPUT_PULLUP);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.println("Initializing MPU6050...");
  mpu.initialize();
  if (!mpu.testConnection()) Serial.println("MPU6050 not connected!");
  else Serial.println("MPU6050 OK");

  // start WiFi (don't block)
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  lastWifiTry = millis();
}

// ----------------- main loop -----------------
void loop() {
  // Background tasks: wifi reconnect attempts + telegram sender
  ensureWiFiConnected();
  trySendPendingTelegram();

  // Check reset button (manual cancel) frequently
  if (digitalRead(RESET_PIN) == LOW) {
    if (millis() - lastBtnTime > DEBOUNCE_MS) {
      lastBtnTime = millis();
      if (alarmActive) {
        alarmActive = false;
        digitalWrite(BUZZER_PIN, LOW);
        Serial.println("Manual reset - alarm cleared");
        queueTelegram("✔ Alarm reset manually.");
      } else {
        Serial.println("Reset pressed (no alarm)");
      }
    }
  }

  // Read accelerometer (fast)
  int16_t ax_raw, ay_raw, az_raw;
  mpu.getAcceleration(&ax_raw, &ay_raw, &az_raw);
  float ax = ax_raw / 16384.0f;
  float ay = ay_raw / 16384.0f;
  float az = az_raw / 16384.0f;
  float g = sqrtf(ax*ax + ay*ay + az*az);

  unsigned long now = millis();

  // If alarm already active, don't run detection (but continue checking button & background tasks)
  if (!alarmActive) {
    // Freefall detection
    if (!freefallDetected) {
      if (g < FREEFALL_THRESHOLD) {
        freefallDetected = true;
        freefallAt = now;
        Serial.printf("Freefall candidate (g=%.2f)\n", g);
      }
    } else {
      // Impact detection within timeout
      if (g > IMPACT_THRESHOLD) {
        // confirmed fall
        alarmActive = true;
        digitalWrite(BUZZER_PIN, HIGH); // immediate buzzer ON
        Serial.printf("Impact detected (g=%.2f) -> ALARM\n", g);
        alertFallNow("⚠ FALL DETECTED! Please check.");
        freefallDetected = false;
      } else if (now - freefallAt > IMPACT_TIMEOUT_MS) {
        // timed out — false candidate
        freefallDetected = false;
        Serial.println("Freefall timed out (no impact).");
      }
    }
  }

  // loop pacing small (fast)
  delay(10);5/
}

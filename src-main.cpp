// ESP32-S3 Home Security Cam — điểm vào. Xem README.md cho sơ đồ đấu dây và lệnh bot.
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>

#include <mutex>

#include "app.h"
#include "config.h"
#include "secrets.h"

volatile bool g_streamPaused = false;

static EventManager events(ALERT_COOLDOWN_MS);
static std::mutex evMu;
static Preferences prefs;

String nowString() {
  time_t t = time(nullptr);
  struct tm tm;
  localtime_r(&t, &tm);
  if (tm.tm_year + 1900 < 2024) return "uptime+" + String(millis() / 1000) + "s";  // chưa có NTP
  char buf[24];
  strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tm);
  return buf;
}

bool isArmed() { return events.armed(); }

void handleEvent(EventType t) {
  Action a;
  bool armed;
  {
    std::lock_guard<std::mutex> g(evMu);
    a = events.onEvent(t, millis());
    armed = events.armed();
  }
  if (t == EventType::ARMED || t == EventType::DISARMED) prefs.putBool("armed", armed);
  if (t == EventType::SIREN_ON) sirenOn();
  if (t == EventType::SIREN_OFF) sirenOff();
  if (a.siren) sirenOn();
  if (a.alert) telegramAlert(t);
  if (!a.log) return;
  String photo = a.photo ? storageSavePhoto(eventName(t)) : "";
  storageAppendLog(formatLogLine(nowString().c_str(), t, armed, photo.length() ? photo.c_str() : nullptr));
}

static void wifiConnect() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // stream mượt hơn
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("[wifi] đang kết nối");
  for (int i = 0; i < 60 && WiFi.status() != WL_CONNECTED; i++) {
    delay(500);
    Serial.print('.');
  }
  Serial.printf("\n[wifi] %s IP=%s\n", WiFi.isConnected() ? "OK" : "LỖI", WiFi.localIP().toString().c_str());
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("\n=== ESP32 Security Cam ===  PSRAM %u KB\n", ESP.getPsramSize() / 1024);

  sirenInit();
  sensorsInit();
  if (!cameraInit()) Serial.println("[cam] KHÔNG có camera — kiểm tra cáp/board env");
  storageInit();

  prefs.begin("secam", false);
  events.setArmed(prefs.getBool("armed", false));

  wifiConnect();
  configTzTime(TZ_INFO, NTP1, NTP2);
  webStart();
  telegramStart();
}

void loop() {
  sensorsLoop();
  sirenLoop();
  delay(10);
}

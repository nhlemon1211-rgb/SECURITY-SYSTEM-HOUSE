// Thẻ SD trên ESP32-CAM AI-Thinker — chế độ 1-bit (chỉ dùng CLK=IO14, CMD=IO15, D0=IO2),
// để trống IO12/IO13 làm UART tới NodeMCU. events.csv (lịch sử) + /img (ảnh) + /clip (AVI).
#include <SD_MMC.h>
#include <esp_camera.h>

#include <mutex>

#include "app.h"
#include "config.h"
#include "core.h"

static const char* LOG_PATH = "/events.csv";
static std::mutex mu;
static bool ok = false;

bool storageInit() {
  // true = 1-bit mode (dùng chân mặc định HS2: CLK14/CMD15/D0 2; IO12/13 còn trống cho UART).
  ok = SD_MMC.begin("/sdcard", true);
  if (!ok) {
    Serial.println("[sd] không mount được thẻ — lịch sử/ảnh sẽ không lưu (cắm microSD FAT32)");
    return false;
  }
  SD_MMC.mkdir("/img");
  SD_MMC.mkdir("/clip");
  if (!SD_MMC.exists(LOG_PATH)) {
    File f = SD_MMC.open(LOG_PATH, FILE_WRITE);
    if (f) f.println("time,event,mode,photo");
  }
  Serial.printf("[sd] OK, %llu MB\n", SD_MMC.cardSize() / (1024 * 1024));
  return true;
}

bool storageOk() { return ok; }

void storageAppendLog(const std::string& line) {
  Serial.printf("[log] %s\n", line.c_str());
  if (!ok) return;
  std::lock_guard<std::mutex> g(mu);
  File f = SD_MMC.open(LOG_PATH, FILE_APPEND);
  if (f) f.println(line.c_str());
}

bool storageWrite(const String& path, const uint8_t* data, size_t len) {
  if (!ok) return false;
  std::lock_guard<std::mutex> g(mu);
  File f = SD_MMC.open(path, FILE_WRITE);
  if (!f) return false;
  return f.write(data, len) == len;
}

String storageSavePhoto(const String& prefix) {
  if (!ok) return "";  // không có thẻ thì khỏi giành camera với task Telegram
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) return "";
  String path = "/img/" + prefix + "_" + String((uint32_t)time(nullptr)) + "_" + String(millis() % 1000) + ".jpg";
  bool w = storageWrite(path, fb->buf, fb->len);
  esp_camera_fb_return(fb);
  return w ? path : "";
}

bool storageRead(const String& path, std::vector<uint8_t>& out) {
  if (!ok) return false;
  std::lock_guard<std::mutex> g(mu);
  File f = SD_MMC.open(path, FILE_READ);
  if (!f || f.isDirectory()) return false;
  out.resize(f.size());
  return f.read(out.data(), out.size()) == out.size();
}

std::vector<std::string> storageHistory(size_t n) {
  TailLines tail(n);
  if (!ok) return tail.lines();
  std::lock_guard<std::mutex> g(mu);
  File f = SD_MMC.open(LOG_PATH, FILE_READ);
  if (!f) return tail.lines();
  f.readStringUntil('\n');  // bỏ header
  while (f.available()) {
    String l = f.readStringUntil('\n');
    l.trim();
    if (l.length()) tail.push(l.c_str());
  }
  return tail.lines();
}

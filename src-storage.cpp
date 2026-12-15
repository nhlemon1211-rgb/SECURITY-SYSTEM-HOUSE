// Thẻ SD: events.csv (lịch sử), /img (ảnh sự kiện), /clip (AVI). Mọi thao tác FS qua 1 mutex.
#include <esp_camera.h>

#include <mutex>

#include "app.h"
#include "board.h"
#include "config.h"

#if SD_USE_SPI
#include <SD.h>
#define STORAGE SD
#else
#include <SD_MMC.h>
#define STORAGE SD_MMC
#endif

static const char* LOG_PATH = "/events.csv";
static std::mutex mu;
static bool ok = false;

bool storageInit() {
#if SD_USE_SPI
  ok = SD.begin(SD_CS_PIN);
#else
  SD_MMC.setPins(SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0);
  ok = SD_MMC.begin("/sdcard", true);  // 1-bit
#endif
  if (!ok) {
    Serial.println("[sd] không mount được thẻ — lịch sử/ảnh sẽ không lưu");
    return false;
  }
  STORAGE.mkdir("/img");
  STORAGE.mkdir("/clip");
  if (!STORAGE.exists(LOG_PATH)) {
    File f = STORAGE.open(LOG_PATH, FILE_WRITE);
    if (f) f.println("time,event,mode,photo");
  }
  Serial.printf("[sd] OK, %llu MB\n", STORAGE.cardSize() / (1024 * 1024));
  return true;
}

bool storageOk() { return ok; }

void storageAppendLog(const std::string& line) {
  Serial.printf("[log] %s\n", line.c_str());
  if (!ok) return;
  std::lock_guard<std::mutex> g(mu);
  File f = STORAGE.open(LOG_PATH, FILE_APPEND);
  if (f) f.println(line.c_str());
}

bool storageWrite(const String& path, const uint8_t* data, size_t len) {
  if (!ok) return false;
  std::lock_guard<std::mutex> g(mu);
  File f = STORAGE.open(path, FILE_WRITE);
  if (!f) return false;
  return f.write(data, len) == len;
}

String storageSavePhoto(const String& prefix) {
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
  File f = STORAGE.open(path, FILE_READ);
  if (!f || f.isDirectory()) return false;
  out.resize(f.size());
  return f.read(out.data(), out.size()) == out.size();
}

std::vector<std::string> storageHistory(size_t n) {
  TailLines tail(n);
  if (!ok) return tail.lines();
  std::lock_guard<std::mutex> g(mu);
  File f = STORAGE.open(LOG_PATH, FILE_READ);
  if (!f) return tail.lines();
  f.readStringUntil('\n');  // bỏ header
  while (f.available()) {
    String l = f.readStringUntil('\n');
    l.trim();
    if (l.length()) tail.push(l.c_str());
  }
  return tail.lines();
}

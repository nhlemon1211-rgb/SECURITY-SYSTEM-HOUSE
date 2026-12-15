// Media: chụp ảnh + quay clip AVI vào thẻ SD (không còn WiFi/Telegram — kênh người dùng là BLE qua NodeMCU).
// Kết quả báo bằng dòng MSG:<text> gửi Node → Node đẩy sang điện thoại (app Serial Bluetooth Terminal).
// Quay clip mất CLIP_SECONDS → chạy task riêng để loop() vẫn đọc UART của Node.
#include <esp_camera.h>

#include "app.h"
#include "config.h"
#include "core.h"

// kind: 0 = ALERT (ảnh + clip) · 1 = SNAP (chỉ ảnh) · 2 = CLIP (chỉ clip)
struct MediaMsg { uint8_t kind; char reason[24]; };
static QueueHandle_t mediaQ;
static volatile bool clipBusy = false;

// Ghi CLIP_SECONDS vào PSRAM rồi lưu SD. Trả path hoặc "".
static String recordClip() {
  uint8_t* buf = (uint8_t*)ps_malloc(CLIP_BUF_BYTES);
  if (!buf) {
    Serial.println("[clip] thiếu PSRAM");
    return "";
  }
  sensor_t* s = esp_camera_sensor_get();
  framesize_t fs = s ? s->status.framesize : FRAMESIZE_VGA;
  AviBuilder avi(buf, CLIP_BUF_BYTES, resolution[fs].width, resolution[fs].height);

  uint32_t start = millis();
  while (millis() - start < CLIP_SECONDS * 1000UL) {
    uint32_t t = millis();
    camera_fb_t* fb = esp_camera_fb_get();
    if (fb) {
      bool room = avi.addFrame(fb->buf, fb->len);
      esp_camera_fb_return(fb);
      if (!room) break;
    }
    int32_t wait = CLIP_FRAME_MS - (int32_t)(millis() - t);
    if (wait > 0) delay(wait);
  }
  size_t len = avi.finish(millis() - start);
  Serial.printf("[clip] %u frame, %u KB\n", avi.frames(), (unsigned)(len / 1024));

  String path = "/clip/clip_" + String((uint32_t)time(nullptr)) + ".avi";
  bool ok = storageWrite(path, buf, len);
  free(buf);
  return ok ? path : String();
}

static void reportPhoto(const String& path) {
  userMsg(path.length() ? "📷 Ảnh: " + path : String("⚠️ Chụp/lưu ảnh lỗi (camera hoặc thẻ SD)"));
}

static void reportClip(const String& path) {
  userMsg(path.length() ? "🎥 Clip: " + path : String("⚠️ Quay/lưu clip lỗi (PSRAM hoặc thẻ SD)"));
}

static void mediaTask(void*) {
  MediaMsg m;
  for (;;) {
    if (xQueueReceive(mediaQ, &m, portMAX_DELAY) != pdTRUE) continue;
    if (m.kind == 1) {
      reportPhoto(storageSavePhoto("snap"));
    } else if (m.kind == 2) {
      reportClip(recordClip());
      clipBusy = false;
    } else {
      // Ảnh cảnh báo đã chụp trong logEvent (main.cpp). Ở đây chỉ quay clip.
      reportClip(recordClip());
      clipBusy = false;
    }
  }
}

// Đang có clip thì bỏ: clip xếp hàng sẽ quay trễ, không còn ghi được sự kiện.
static bool enqueue(uint8_t kind, const char* reason) {
  if (!mediaQ) return false;
  if (kind != 1) {
    if (clipBusy) return false;
    clipBusy = true;
  }
  MediaMsg m;
  m.kind = kind;
  strncpy(m.reason, reason ? reason : "", sizeof m.reason - 1);
  m.reason[sizeof m.reason - 1] = 0;
  if (xQueueSend(mediaQ, &m, 0) != pdTRUE) {
    if (kind != 1) clipBusy = false;
    return false;
  }
  return true;
}

bool mediaAlertClip(const char* reason) { return enqueue(0, reason); }
bool mediaSnap() { return enqueue(1, nullptr); }
bool mediaClip() { return enqueue(2, nullptr); }

void mediaStart() {
  mediaQ = xQueueCreate(4, sizeof(MediaMsg));
  xTaskCreatePinnedToCore(mediaTask, "media", 8192, nullptr, 1, nullptr, 0);
}

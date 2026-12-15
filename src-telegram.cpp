// Task Telegram: nhận lệnh (UniversalTelegramBot.getUpdates) + gửi ảnh/clip (multipart tự viết, gửi theo chunk).
#include <UniversalTelegramBot.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_camera.h>

#include "app.h"
#include "config.h"
#include "secrets.h"

static WiFiClientSecure pollClient;
static UniversalTelegramBot bot(BOT_TOKEN, pollClient);
static QueueHandle_t alertQ;

static void secure(WiFiClientSecure& c) {
#ifdef TG_INSECURE
  c.setInsecure();
#else
  c.setCACert(TELEGRAM_CERTIFICATE_ROOT);
#endif
}

static bool sendFile(const char* method, const char* field, const char* filename, const char* mime,
                     const uint8_t* data, size_t len, const String& caption) {
  WiFiClientSecure c;
  secure(c);
  c.setTimeout(30);
  if (!c.connect("api.telegram.org", 443)) {
    Serial.println("[tg] connect lỗi");
    return false;
  }
  const String b = "esp32secam7MA4YWxk";
  String head = "--" + b + "\r\nContent-Disposition: form-data; name=\"chat_id\"\r\n\r\n" CHAT_ID "\r\n";
  if (caption.length())
    head += "--" + b + "\r\nContent-Disposition: form-data; name=\"caption\"\r\n\r\n" + caption + "\r\n";
  head += "--" + b + "\r\nContent-Disposition: form-data; name=\"" + field + "\"; filename=\"" + filename +
          "\"\r\nContent-Type: " + mime + "\r\n\r\n";
  String tail = "\r\n--" + b + "--\r\n";

  c.printf("POST /bot%s/%s HTTP/1.1\r\nHost: api.telegram.org\r\n", BOT_TOKEN, method);
  c.printf("Content-Type: multipart/form-data; boundary=%s\r\n", b.c_str());
  c.printf("Content-Length: %u\r\nConnection: close\r\n\r\n", (unsigned)(head.length() + len + tail.length()));
  c.print(head);
  for (size_t off = 0; off < len;) {
    size_t n = c.write(data + off, min((size_t)4096, len - off));
    if (n == 0) {
      Serial.println("[tg] ghi lỗi giữa chừng");
      return false;
    }
    off += n;
  }
  c.print(tail);

  String status = c.readStringUntil('\n');
  bool ok = status.indexOf(" 200") > 0;
  if (!ok) Serial.printf("[tg] %s -> %s\n", method, status.c_str());
  c.stop();
  return ok;
}

static bool sendSnapshot(const String& caption) {
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) return false;
  bool ok = sendFile("sendPhoto", "photo", "snap.jpg", "image/jpeg", fb->buf, fb->len, caption);
  esp_camera_fb_return(fb);
  return ok;
}

// Ghi CLIP_SECONDS vào PSRAM → gửi Telegram → lưu SD.
static bool recordAndSendClip(const String& caption) {
  uint8_t* buf = (uint8_t*)ps_malloc(CLIP_BUF_BYTES);
  if (!buf) {
    Serial.println("[clip] thiếu PSRAM");
    return false;
  }
  g_streamPaused = true;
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
  g_streamPaused = false;
  Serial.printf("[clip] %u frame, %u KB\n", avi.frames(), (unsigned)(len / 1024));

  String name = "clip_" + String((uint32_t)time(nullptr)) + ".avi";
  bool ok = sendFile("sendDocument", "document", name.c_str(), "video/x-msvideo", buf, len, caption);
  storageWrite("/clip/" + name, buf, len);
  free(buf);
  return ok;
}

static String statusText() {
  String s = "🛡 " + String(isArmed() ? "ARMED" : "DISARMED");
  s += "\n🚪 Cửa: " + String(doorIsOpen() ? "MỞ" : "đóng");
  s += "\n🔊 Còi: " + String(sirenActive() ? "ĐANG KÊU" : "tắt");
  s += "\n📶 " + WiFi.localIP().toString() + " RSSI " + String(WiFi.RSSI());
  s += "\n💾 SD: " + String(storageOk() ? "OK" : "LỖI");
  s += "\n⏱ Uptime " + String(millis() / 60000) + " phút, PSRAM trống " + String(ESP.getFreePsram() / 1024) + " KB";
  return s;
}

static void handleCommand(const String& chatId, String text) {
  text.trim();
  int at = text.indexOf('@');  // /snap@MyBot → /snap
  int sp = text.indexOf(' ');
  String cmd = text.substring(0, at > 0 && (sp < 0 || at < sp) ? at : (sp > 0 ? sp : text.length()));
  String arg = sp > 0 ? text.substring(sp + 1) : "";

  if (cmd == "/arm") {
    handleEvent(EventType::ARMED);
    bot.sendMessage(chatId, "🛡 Đã BẬT báo động");
  } else if (cmd == "/disarm") {
    handleEvent(EventType::DISARMED);
    sirenOff();
    bot.sendMessage(chatId, "🔓 Đã TẮT báo động");
  } else if (cmd == "/status") {
    bot.sendMessage(chatId, statusText());
  } else if (cmd == "/snap") {
    if (!sendSnapshot(nowString())) bot.sendMessage(chatId, "Chụp/gửi ảnh lỗi");
  } else if (cmd == "/clip") {
    bot.sendMessage(chatId, "🎥 Đang quay " + String(CLIP_SECONDS) + "s…");
    if (!recordAndSendClip(nowString())) bot.sendMessage(chatId, "Quay/gửi clip lỗi");
  } else if (cmd == "/siren") {
    bool on = arg == "on";
    handleEvent(on ? EventType::SIREN_ON : EventType::SIREN_OFF);
    bot.sendMessage(chatId, on ? "🔊 Còi BẬT" : "🔇 Còi TẮT");
  } else if (cmd == "/history") {
    int n = constrain(arg.toInt() > 0 ? arg.toInt() : 10, 1, 30);
    String msg = "📜 " + String(n) + " sự kiện gần nhất:\n";
    for (auto& l : storageHistory(n)) msg += String(l.c_str()) + "\n";
    bot.sendMessage(chatId, msg);
  } else {
    bot.sendMessage(chatId,
                    "/arm /disarm /status\n/snap — ảnh\n/clip — video " + String(CLIP_SECONDS) +
                        "s\n/siren on|off\n/history [n]");
  }
}

static void telegramTask(void*) {
  uint32_t lastPoll = 0;
  for (;;) {
    EventType cause;
    if (xQueueReceive(alertQ, &cause, 0) == pdTRUE) {
      String cap = "🚨 XÂM NHẬP: " + String(eventName(cause)) + " lúc " + nowString();
      sendSnapshot(cap);
      recordAndSendClip(cap + " (clip)");
      xQueueReset(alertQ);  // gộp các trigger dồn trong lúc quay
    }
    if (WiFi.isConnected() && millis() - lastPoll >= TG_POLL_MS) {
      lastPoll = millis();
      int n = bot.getUpdates(bot.last_message_received + 1);
      for (int i = 0; i < n; i++) {
        if (bot.messages[i].chat_id != CHAT_ID) continue;  // chỉ chủ nhà
        handleCommand(bot.messages[i].chat_id, bot.messages[i].text);
      }
    }
    delay(50);
  }
}

void telegramAlert(EventType cause) {
  if (alertQ) xQueueSend(alertQ, &cause, 0);
}

void telegramStart() {
  secure(pollClient);
  alertQ = xQueueCreate(4, sizeof(EventType));
  xTaskCreatePinnedToCore(telegramTask, "tg", 16384, nullptr, 1, nullptr, 0);
  bot.sendMessage(CHAT_ID, "✅ Camera khởi động — " + WiFi.localIP().toString() + "\n" + statusText());
}

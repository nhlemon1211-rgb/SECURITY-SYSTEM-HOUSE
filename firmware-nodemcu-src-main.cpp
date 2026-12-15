// NodeMCU-32 — BỘ ĐIỀU KHIỂN (não). FSM arm/cooldown + hướng ra/vào (lib/core).
// 3 đường: UNO (Serial1 9600) · ESP32-CAM (Serial2 115200) · BLE điện thoại (SoftwareSerial 38400).
// 2026-11-13: BLE là kênh người dùng DUY NHẤT (app Android "Serial Bluetooth Terminal", bỏ Telegram/WiFi):
// Node gửi mọi thông báo; CAM chỉ chụp/quay/ghi SD và trả lời truy vấn (MSG:). Protocol: docs/PROTOCOL.md.
#include <Arduino.h>
#include <Preferences.h>
#include <SoftwareSerial.h>
#include <sys/time.h>

#include <string>

#include "core.h"

#define PIN_BT_RX    32  // ← ZS-040 TXD
#define PIN_BT_TX    33  // → ZS-040 RXD
#define PIN_BT_STATE 34  // ← ZS-040 STATE (tuỳ chọn)
#define PIN_UNO_RX   26  // ← UNO D3 (qua cầu chia áp)
#define PIN_UNO_TX   27  // → UNO D2
#define PIN_CAM_RX   16  // ← ESP32-CAM IO12
#define PIN_CAM_TX   17  // → ESP32-CAM IO13

#define ALERT_COOLDOWN_MS   60000UL
#define SIREN_DURATION_MS   30000UL
#define DIRECTION_WINDOW_MS 4000UL   // cửa sổ ghép PIR↔SRF05 thành 1 lượt ra/vào
#define UNO_TIMEOUT_MS      5000UL   // không nghe UNO quá lâu → báo mất cảm biến
#define STATUS_MS           1000UL   // ST:* gửi CAM, kiêm heartbeat
#define CAM_TIMEOUT_MS      5000UL   // CAM gửi HB mỗi 1s
#define NOTIFY_MIN_MS       60000UL  // thông báo thường: mỗi loại tối đa 1 tin/phút
#define BT_CHUNK            20       // BLE notify 20 byte/gói
#define BT_GAP_MS           25       // giãn cách giữa các gói để module kịp đẩy đi
#define BT_QUEUE_MAX        4096     // đầy thì bỏ tin mới (điện thoại không kết nối lâu)
#define TZ_INFO             "ICT-7"  // UTC+7

static EspSoftwareSerial::UART bt;
static HardwareSerial& uno = Serial1;
static HardwareSerial& cam = Serial2;

static EventManager events(ALERT_COOLDOWN_MS);
static DirectionDetector dir(DIRECTION_WINDOW_MS);
static SirenTimer siren;
static Preferences prefs;

static LinkWatch unoLink(UNO_TIMEOUT_MS);
static bool unoPir = false;
static int unoCm = -1;

static LinkWatch camLink(CAM_TIMEOUT_MS);
static EventThrottle throttle(NOTIFY_MIN_MS);
static bool notifyOn = true;

// ---- BLE: hàng đợi gửi, nhả từng gói ≤20B không cắt đôi ký tự UTF-8 ----
// bt.write chặn ~260µs/byte; gửi dồn cả dòng dài làm nghẽn đọc UART và tràn bộ đệm module.
static std::string btQueue;

static void btSay(const char* text) {
  Serial.printf("[>BLE] %s\n", text);
  if (btQueue.size() + strlen(text) + 2 > BT_QUEUE_MAX) return;
  btQueue += text;
  btQueue += "\r\n";
}
static void btSay(const String& text) { btSay(text.c_str()); }

static void btPump() {
  static uint32_t last = 0;
  if (btQueue.empty() || millis() - last < BT_GAP_MS) return;
  last = millis();
  size_t n = utf8ChunkLen(btQueue.data(), btQueue.size(), BT_CHUNK);
  bt.write((const uint8_t*)btQueue.data(), n);
  btQueue.erase(0, n);
}

// ---- giờ: người dùng đặt qua BLE (không còn NTP). Node giữ giờ, gửi lại cho CAM mỗi lần CAM khởi động ----
static bool clockSet() { return time(nullptr) >= 1704067200L; }  // ≥ 2024-01-01
static String nowStr() {
  if (!clockSet()) return "uptime+" + String(millis() / 1000) + "s";
  time_t t = time(nullptr);
  struct tm tm;
  localtime_r(&t, &tm);
  char buf[24];
  strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tm);
  return buf;
}
static void sendClockToCam() {
  if (!clockSet()) return;
  char l[24];
  snprintf(l, sizeof l, "TIME:%ld", (long)time(nullptr));
  cam.println(l);
}

// Thông báo hệ thống/cảnh báo: luôn gửi. Thông báo thường: tắt được bằng "notify off", 1 tin/phút/loại.
static void notifyAlways(const char* emoji, const char* event) {
  btSay(String(emoji) + " " + eventLabel(event) + " — " + nowStr());
}
static void notifyActivity(const char* event) {
  if (notifyOn && throttle.allow(event, millis())) notifyAlways("👁", event);
}

// ---- tiện ích gửi ----
static void toCam(const char* s) { cam.println(s); Serial.printf("[>CAM] %s\n", s); }
static void toUno(const char* s) { uno.println(s); Serial.printf("[>UNO] %s\n", s); }

static void lcdStatusLine(char* l, size_t n) {
  snprintf(l, n, "L1:%s %s", events.armed() ? "ARMED" : "disarm", siren.active(millis()) ? "!COI" : "");
}

static void pushLcdStatus() {
  char l[20];
  lcdStatusLine(l, sizeof l);
  toUno(l);
}

static void setArmed(bool on) {
  bool changed = on != events.armed();
  events.setArmed(on);
  prefs.putBool("armed", on);
  toCam(on ? "ARM:1" : "ARM:0");
  pushLcdStatus();
  if (changed) notifyAlways(on ? "🛡" : "🔓", on ? "ARMED" : "DISARMED");
  else btSay(on ? "🛡 Báo động vẫn đang BẬT" : "🔓 Báo động vẫn đang TẮT");
}

static void sirenStart() {
  bool was = siren.active(millis());
  siren.start(millis(), SIREN_DURATION_MS);
  toUno("BUZ:1");
  toCam("SIREN:1");
  pushLcdStatus();
  if (!was) notifyAlways("🔊", "SIREN_ON");
}
static void sirenStop() {
  bool was = siren.active(millis());
  siren.stop();
  toUno("BUZ:0");
  toCam("SIREN:0");
  pushLcdStatus();
  if (was) notifyAlways("🔇", "SIREN_OFF");
}

// Cảnh báo xâm nhập: báo điện thoại ngay từ Node (không chờ CAM), CAM chụp/quay rồi báo tên file.
static void raiseAlert(const char* event) {
  char l[24];
  snprintf(l, sizeof l, "ALERT:%s", event);
  toCam(l);
  notifyAlways("🚨 XÂM NHẬP:", event);
  if (!camLink.up()) btSay("⚠️ Mất liên lạc ESP32-CAM: cảnh báo này không có ảnh/clip");
}

// ---- sự kiện cảm biến từ UNO ----
static void onMotion() {
  // lịch sử ra/vào: PIR hoàn tất một cặp với SRF05?
  Direction d = dir.onPir(millis());
  if (d == Direction::ENTER) { toCam("LOG:ENTER"); notifyActivity("ENTER"); }
  else if (d == Direction::EXIT) { toCam("LOG:EXIT"); notifyActivity("EXIT"); }

  // báo động: PIR là nguồn kích
  Action a = events.onEvent(EventType::MOTION, millis());
  if (a.alert) raiseAlert("MOTION");
  else if (a.log) toCam("LOG:MOTION");  // armed còn cooldown: vừa có cảnh báo, không nhắn thêm
  else notifyActivity("MOTION");        // disarmed: chỉ thông báo, không ghi lịch sử
  if (a.siren) sirenStart();
}

static void onNear() {
  Action a = events.onEvent(EventType::NEAR, millis());
  if (a.alert) raiseAlert("NEAR");
  else if (a.log) toCam("LOG:NEAR");
  else notifyActivity("NEAR");
  if (a.siren) sirenStart();
}

static void onDoor() {
  Direction d = dir.onSrf05(millis());
  if (d == Direction::ENTER) { toCam("LOG:ENTER"); notifyActivity("ENTER"); }
  else if (d == Direction::EXIT) { toCam("LOG:EXIT"); notifyActivity("EXIT"); }
  // DOOR (khung cửa) chỉ góp vào hướng ra/vào; báo động siêu âm đi qua NEAR, ngưỡng gần hơn.
}

// ---- parser từng đường ----
static void handleUno(char* line) {
  unoLink.seen(millis());
  if (parseSensorLine(line, unoPir, unoCm)) return;  // 1 dòng/giây, không in kẻo ngập log
  Serial.printf("[UNO] %s\n", line);  // debug: thấy mọi byte UNO gửi sang (xác nhận link)
  if (!strcmp(line, "PIR")) onMotion();
  else if (!strcmp(line, "DOOR")) onDoor();
  else if (!strcmp(line, "NEAR")) onNear();
}

static void handleCam(char* line) {
  camLink.seen(millis());
  if (!strcmp(line, "HB")) return;  // 1 dòng/giây, không in
  if (!strncmp(line, "MSG:", 4)) { btSay(line + 4); return; }  // tin CAM gửi điện thoại (đã in ở btSay)
  Serial.printf("[CAM] %s\n", line);
  if (!strncmp(line, "CMD:", 4)) {
    char* p = line + 4;
    if (!strcmp(p, "ARM")) setArmed(true);
    else if (!strcmp(p, "DISARM")) { setArmed(false); sirenStop(); }
    else if (!strcmp(p, "SIREN:ON")) sirenStart();
    else if (!strcmp(p, "SIREN:OFF")) sirenStop();
    else if (!strcmp(p, "HELLO")) { toCam(events.armed() ? "ARM:1" : "ARM:0"); sendClockToCam(); }
  }
}

static const char HELP_TEXT[] =
    "Lệnh: arm · disarm · status · snap · clip · siren on|off · notify on|off · history [n] · "
    "time YYYY-MM-DD HH:MM · help";

// Lệnh cần CAM: báo thẳng khi mất CAM thay vì im lặng.
static void toCamOrWarn(const char* line) {
  if (camLink.up()) toCam(line);
  else btSay("⚠️ Mất liên lạc ESP32-CAM, lệnh này chưa có tác dụng");
}

static void statusReply() {
  bool unoOk = unoLink.up();
  btSay(String("🛡 ") + (events.armed() ? "ARMED" : "DISARMED") + " · 🔊 Còi " +
        (siren.active(millis()) ? "ĐANG HÚ" : "tắt") + " · 🔔 Thông báo " + (notifyOn ? "bật" : "tắt"));
  btSay(String("🔗 UNO ") + (unoOk ? "tốt" : "MẤT") + " · CAM " + (camLink.up() ? "tốt" : "MẤT") + " · 🕒 " + nowStr());
  if (camLink.up()) toCam("Q:STATUS");  // CAM trả thêm camera/SD/siêu âm
}

// Lệnh text từ điện thoại (BLE) hoặc USB. Chấp nhận dấu '/' đầu như lệnh Telegram cũ.
static void runTextCommand(char* line) {
  if (*line == '/') line++;
  char* arg = (char*)"";
  char* sp = strchr(line, ' ');
  if (sp) { *sp = 0; arg = sp + 1; }
  for (char* c = line; *c; c++) *c = tolower(*c);

  if (!strcmp(line, "arm")) setArmed(true);
  else if (!strcmp(line, "disarm")) { setArmed(false); sirenStop(); }
  else if (!strcmp(line, "siren")) {
    if (!strcmp(arg, "on")) sirenStart();
    else if (!strcmp(arg, "off")) sirenStop();
    else btSay("Dùng: siren on | siren off");
  } else if (!strcmp(line, "status")) statusReply();
  else if (!strcmp(line, "snap")) toCamOrWarn("SNAP");
  else if (!strcmp(line, "clip")) toCamOrWarn("CLIP");
  else if (!strcmp(line, "history")) {
    char q[24];
    snprintf(q, sizeof q, "Q:HISTORY:%d", atoi(arg));
    toCamOrWarn(q);
  } else if (!strcmp(line, "notify")) {
    if (!strcmp(arg, "on") || !strcmp(arg, "off")) {
      notifyOn = !strcmp(arg, "on");
      prefs.putBool("notify", notifyOn);
    }
    btSay(String("🔔 Thông báo thường: ") + (notifyOn ? "bật" : "tắt") + ". Cảnh báo và lỗi liên lạc luôn gửi.");
  } else if (!strcmp(line, "time")) {
    ClockTime t;
    if (!parseClockTime(arg, t)) { btSay("Dùng: time 2026-11-13 14:30 (giờ Việt Nam)"); return; }
    struct tm tm = {};
    tm.tm_year = t.year - 1900; tm.tm_mon = t.month - 1; tm.tm_mday = t.day;
    tm.tm_hour = t.hour; tm.tm_min = t.minute; tm.tm_sec = t.second; tm.tm_isdst = -1;
    struct timeval tv = {mktime(&tm), 0};
    settimeofday(&tv, nullptr);
    sendClockToCam();
    btSay("🕒 Đã đặt giờ: " + nowStr());
  } else if (!strcmp(line, "help")) btSay(HELP_TEXT);
  else btSay(String("? Không hiểu lệnh '") + line + "'. " + HELP_TEXT);
}
static void handleBt(char* line) { runTextCommand(line); }
// Điều khiển qua USB Serial (COM5): cùng bộ lệnh như BLE, khỏi cần điện thoại. Trả lời in ra USB qua log [>BLE].
static void handleUsb(char* line) {
  Serial.printf("USB> %s\n", line);
  runTextCommand(line);
}

// đọc 1 stream theo dòng vào buf riêng, gọi handler
template <uint8_t SLOT, size_t CAP>
static void pump(Stream& in, void (*handler)(char*)) {
  static char buf[CAP];
  static size_t len = 0;
  while (in.available()) {
    char c = in.read();
    if (c == '\n' || len == CAP - 1) {
      buf[len] = 0;
      if (len) handler(buf);
      len = 0;
    } else if (c != '\r') {
      buf[len++] = c;
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("\n=== NodeMCU-32 controller ===  chip %s rev%d, PSRAM %u KB\n", ESP.getChipModel(),
                ESP.getChipRevision(), ESP.getPsramSize() / 1024);

  bt.begin(38400, SWSERIAL_8N1, PIN_BT_RX, PIN_BT_TX);   // module BLE "HC-05" @38400 (đo 2026-10-31)
  uno.begin(9600, SERIAL_8N1, PIN_UNO_RX, PIN_UNO_TX);
  cam.setRxBufferSize(1024);  // CAM xả nhiều dòng MSG (history) liền nhau
  cam.begin(115200, SERIAL_8N1, PIN_CAM_RX, PIN_CAM_TX);
  pinMode(PIN_BT_STATE, INPUT);

  setenv("TZ", TZ_INFO, 1);
  tzset();
  prefs.begin("secam", false);
  notifyOn = prefs.getBool("notify", true);
  events.setArmed(prefs.getBool("armed", false));
  Serial.printf("[boot] armed=%d (khôi phục từ NVS)\n", events.armed());

  toCam(events.armed() ? "ARM:1" : "ARM:0");
  pushLcdStatus();
  Serial.println("BT 38400 (P32/P33) · UNO 9600 (P26/P27) · CAM 115200 (P16/P17)");
  btSay(String("✅ Hệ thống khởi động · ") + (events.armed() ? "ARMED" : "DISARMED") + " · gõ help để xem lệnh");
}

void loop() {
  pump<0, 32>(uno, handleUno);
  pump<1, 256>(cam, handleCam);
  pump<2, 48>(bt, handleBt);
  pump<3, 64>(Serial, handleUsb);  // điều khiển qua USB (COM5)
  btPump();

  // còi hết giờ → tắt
  static bool sirenWas = false;
  bool sirenNow = siren.active(millis());
  if (sirenWas && !sirenNow) { toUno("BUZ:0"); toCam("SIREN:0"); pushLcdStatus(); notifyAlways("🔇", "SIREN_OFF"); }
  sirenWas = sirenNow;

  // Liên lạc UNO + trạng thái gửi CAM. Trong UNO_TIMEOUT_MS đầu chưa kết luận mất (đang cùng khởi động).
  LinkWatch::Change ch = unoLink.poll(millis());
  if (ch == LinkWatch::Change::LOST) notifyAlways("⚠️", "UNO_LOST");
  else if (ch == LinkWatch::Change::RESTORED) notifyAlways("✅", "UNO_OK");
  LinkWatch::Change cc = camLink.poll(millis());
  if (cc == LinkWatch::Change::LOST) notifyAlways("⚠️", "CAM_LOST");
  else if (cc == LinkWatch::Change::RESTORED) notifyAlways("✅", "CAM_OK");

  static uint32_t lastStatus = 0;
  if (millis() - lastStatus >= STATUS_MS) {
    lastStatus = millis();
    bool unoOk = unoLink.up() || millis() < UNO_TIMEOUT_MS;
    char st[40];
    snprintf(st, sizeof st, "ST:%d,%d,%d,%d,%d", events.armed(), sirenNow, unoOk, unoLink.up() && unoPir,
             unoLink.up() ? unoCm : -1);
    cam.println(st);  // không qua toCam: 1 dòng/giây sẽ ngập log USB

    // UNO bỏ dòng L1 bị méo; gửi lại định kỳ để LCD tự đúng lại.
    static uint8_t lcdTick = 0;
    if (++lcdTick >= 3) {
      lcdTick = 0;
      char l[20];
      lcdStatusLine(l, sizeof l);
      uno.println(l);
    }

    // SoftwareSerial của UNO bán song công: lệnh tới đúng lúc UNO đang gửi S: có thể mất → lặp lại.
    static uint8_t buzOffRepeats = 0;
    if (sirenNow) {
      uno.println("BUZ:1");
      buzOffRepeats = 3;
    } else if (buzOffRepeats) {
      uno.println("BUZ:0");
      buzOffRepeats--;
    }
  }
}

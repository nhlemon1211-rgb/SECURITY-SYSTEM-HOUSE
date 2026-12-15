// ESP32-CAM AI-Thinker — CAMERA + SD (không WiFi/Telegram, 2026-11-13: kênh người dùng = BLE qua NodeMCU).
// Nhận sự kiện/lệnh từ NodeMCU qua Serial2 (IO13 RX / IO12 TX, 115200). Protocol: docs/PROTOCOL.md.
// Node quyết định báo động + gửi thông báo lên điện thoại; CAM chụp/quay/ghi SD và trả lời truy vấn (Q:*).
#include <Arduino.h>
#include <sys/time.h>

#include "app.h"
#include "config.h"

#define LINK_RX 13  // ← NodeMCU P17 (TX2)
#define LINK_TX 12  // → NodeMCU P16 (RX2). IO12 strapping: chỉ làm ngõ ra

static SensorState g_state;                // chỉ cập nhật từ dòng ST của Node
static bool g_stateSeen = false;
static bool g_cameraOk = false;
bool cameraOk() { return g_cameraOk; }
static LinkWatch g_nodeLink(NODE_TIMEOUT_MS);

bool isArmed() { return g_state.armed; }
bool sirenActive() { return g_state.siren; }
SensorState sensorState() { return g_state; }
bool nodeOnline() { return g_nodeLink.up(); }

void nodeSend(const char* s) {
  Serial2.println(s);
  Serial.printf("[>NODE] %s\n", s);
}

// Mỗi dòng của text thành 1 dòng MSG: (Node chuyển nguyên văn sang BLE).
void userMsg(const String& text) {
  int start = 0;
  while (start <= (int)text.length()) {
    int nl = text.indexOf('\n', start);
    if (nl < 0) nl = text.length();
    Serial2.print("MSG:");
    Serial2.println(text.substring(start, nl));
    start = nl + 1;
  }
  Serial.printf("[>BLE] %s\n", text.c_str());
}

String nowString() {
  time_t t = time(nullptr);
  struct tm tm;
  localtime_r(&t, &tm);
  if (tm.tm_year + 1900 < 2024) return "uptime+" + String(millis() / 1000) + "s";  // chưa đặt giờ (lệnh time qua BLE)
  char buf[24];
  strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tm);
  return buf;
}

// Ghi 1 sự kiện vào events.csv. withPhoto: chụp ảnh kèm để đối chiếu. Trả path ảnh hoặc "".
static String logEvent(const char* event, bool withPhoto) {
  String photo = withPhoto ? storageSavePhoto(event) : String();
  std::string line = nowString().c_str();
  line += ',';
  line += event;
  line += g_state.armed ? ",ARMED," : ",DISARMED,";
  if (photo.length()) line += photo.c_str();
  storageAppendLog(line);
  return photo;
}

// So trạng thái mới với cũ để GHI SD khi đổi (thông báo lên điện thoại do Node lo, tránh báo trùng).
static void applyStatus(const SensorState& n) {
  bool hadState = g_stateSeen;
  SensorState old = g_state;
  if (!hadState) old.unoOk = true;
  g_state = n;
  g_stateSeen = true;
  if (hadState && n.armed != old.armed) logEvent(n.armed ? "ARMED" : "DISARMED", false);
  if (hadState && n.siren != old.siren) logEvent(n.siren ? "SIREN_ON" : "SIREN_OFF", false);
  if (n.unoOk != old.unoOk) logEvent(n.unoOk ? "UNO_OK" : "UNO_LOST", false);
}

static String statusText() {
  SensorState st = sensorState();
  String s = "📷 CAM: camera " + String(cameraOk() ? "OK" : "LỖI") + " · SD " + String(storageOk() ? "OK" : "LỖI");
  s += "\n📏 Siêu âm: " + (st.cm < 0 ? String("không đo được") : String(st.cm) + " cm") +
       " · PIR " + String(st.pir ? "CÓ" : "không");
  s += "\n🕒 Giờ CAM: " + nowString();
  s += "\n⏱ Uptime " + String(millis() / 60000) + " phút, PSRAM trống " + String(ESP.getFreePsram() / 1024) + " KB";
  return s;
}

// Truy vấn người dùng do Node chuyển sang: Q:STATUS, Q:HISTORY:<n>.
static void handleQuery(const char* q) {
  if (!strcmp(q, "STATUS")) {
    userMsg(statusText());
  } else if (!strncmp(q, "HISTORY", 7)) {
    int n = q[7] == ':' ? atoi(q + 8) : 0;
    n = constrain(n > 0 ? n : 10, 1, 30);
    String msg = "📜 " + String(n) + " sự kiện gần nhất:";
    if (!storageOk()) msg += "\n(thẻ SD lỗi)";
    for (auto& l : storageHistory(n)) msg += "\n" + String(l.c_str());
    userMsg(msg);
  }
}

// TIME:<epoch> từ Node (người dùng đặt giờ qua BLE; Node gửi lại mỗi lần CAM khởi động).
static void setClock(const char* epoch) {
  long v = atol(epoch);
  if (v < 1704067200L) return;  // < 2024-01-01: bỏ
  struct timeval tv = {v, 0};
  settimeofday(&tv, nullptr);
  Serial.printf("[time] %s\n", nowString().c_str());
}

// Xử lý 1 dòng từ NodeMCU.
static void handleNode(const char* line) {
  g_nodeLink.seen(millis());
  SensorState st;
  if (parseStatusLine(line, st)) {  // 1 dòng/giây, không in kẻo ngập log
    applyStatus(st);
    return;
  }
  Serial.printf("[NODE] %s\n", line);
  if (!strncmp(line, "ALERT:", 6)) {
    bool clip = mediaAlertClip(line + 6);  // quay ngay từ lúc có sự kiện; ảnh chụp trong logEvent
    String photo = logEvent(line + 6, true);
    userMsg(photo.length() ? "📷 Ảnh cảnh báo: " + photo : String("⚠️ Không lưu được ảnh cảnh báo"));
    if (!clip) userMsg("🎥 Đang có clip khác, cảnh báo này chỉ có ảnh");
  } else if (!strncmp(line, "LOG:", 4)) {
    logEvent(line + 4, true);
  } else if (!strcmp(line, "SNAP")) {
    mediaSnap();
  } else if (!strcmp(line, "CLIP")) {
    userMsg(mediaClip() ? "🎥 Đang quay " + String(CLIP_SECONDS) + "s…" : String("🎥 Đang có clip khác, thử lại sau"));
  } else if (!strncmp(line, "Q:", 2)) {
    handleQuery(line + 2);
  } else if (!strncmp(line, "TIME:", 5)) {
    setClock(line + 5);
  }
}

static void pumpNode() {
  static char buf[96];
  static size_t len = 0;
  while (Serial2.available()) {
    char c = Serial2.read();
    if (c == '\n' || len == sizeof(buf) - 1) {
      buf[len] = 0;
      if (len) handleNode(buf);
      len = 0;
    } else if (c != '\r') {
      buf[len++] = c;
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  // In banner TRƯỚC khi đụng IO12 (strapping MTDI): nếu PSRAM=0 thì VDD_SDIO đang 1.8V
  // (IO12 bị kéo HIGH lúc reset) → cần sửa phần cứng (pulldown IO12 / efuse 3.3V). Xem docs.
  Serial.printf("\n=== ESP32-CAM security ===  chip %s rev%d, PSRAM %u KB\n", ESP.getChipModel(),
                ESP.getChipRevision(), ESP.getPsramSize() / 1024);
  if (ESP.getPsramSize() == 0)
    Serial.println("[!] PSRAM=0 → nghi IO12 strapping (VDD_SDIO 1.8V). Camera/clip sẽ lỗi. Xem docs/WIRING.md.");
  Serial2.setRxBufferSize(1024);  // loop có lúc bận ghi SD
  Serial2.begin(115200, SERIAL_8N1, LINK_RX, LINK_TX);
  setenv("TZ", TZ_INFO, 1);  // giờ người dùng đặt là giờ địa phương
  tzset();

  g_cameraOk = cameraInit();
  if (!g_cameraOk) Serial.println("[cam] KHÔNG có camera — kiểm tra cáp/đế");
  storageInit();
  mediaStart();

  Serial2.println();  // IO12 phát ~54 byte rác lúc boot, không có \n: xả để rác không dính vào đầu dòng HELLO bên Node
  nodeSend("CMD:HELLO");  // báo Node CAM đã online → Node đẩy lại ARM:x hiện tại
  Serial.println("[link] Serial2 RX IO13 / TX IO12 @115200");
}

void loop() {
  pumpNode();
  // Mất Node thì không còn đường báo ra điện thoại: chỉ ghi SD.
  LinkWatch::Change ch = g_nodeLink.poll(millis());
  if (ch == LinkWatch::Change::LOST) logEvent("NODE_LOST", false);
  else if (ch == LinkWatch::Change::RESTORED) logEvent("NODE_OK", false);
  // Heartbeat cho Node biết CAM còn sống (Node báo "Mất liên lạc ESP32-CAM" lên điện thoại).
  static uint32_t lastHb = 0;
  if (millis() - lastHb >= 1000) {
    lastHb = millis();
    Serial2.println("HB");
  }
  delay(10);
}

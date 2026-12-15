// Logic thuần (không phụ thuộc Arduino) — test được bằng `pio test -e native`.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <map>
#include <string>
#include <vector>

enum class EventType : uint8_t { MOTION, NEAR, DOOR_OPEN, DOOR_CLOSE, ARMED, DISARMED, SIREN_ON, SIREN_OFF };

const char* eventName(EventType t);

// Việc cần làm sau một sự kiện.
struct Action {
  bool log;    // ghi vào events.csv
  bool photo;  // chụp + lưu ảnh kèm dòng log
  bool alert;  // gửi Telegram ảnh + clip
  bool siren;  // bật còi
};

// FSM arm/disarm + cooldown chống spam cảnh báo.
class EventManager {
 public:
  explicit EventManager(uint32_t cooldownMs) : cooldownMs_(cooldownMs) {}
  void setArmed(bool on) {
    if (on && !armed_) alerted_ = false;
    armed_ = on;
  }
  bool armed() const { return armed_; }
  Action onEvent(EventType t, uint32_t nowMs);

 private:
  uint32_t cooldownMs_;
  bool armed_ = false;
  bool alerted_ = false;
  uint32_t lastAlertMs_ = 0;
};

// Còi tự tắt sau một khoảng (an toàn với tràn millis()).
class SirenTimer {
 public:
  void start(uint32_t nowMs, uint32_t durationMs) { on_ = true; startMs_ = nowMs; durMs_ = durationMs; }
  void stop() { on_ = false; }
  bool active(uint32_t nowMs);

 private:
  bool on_ = false;
  uint32_t startMs_ = 0, durMs_ = 0;
};

// Hướng ra/vào suy từ THỨ TỰ 2 cảm biến trong một cửa sổ thời gian (DECISIONS 2026-10-30):
//   SRF05 (khung cửa) trước rồi PIR (nhìn vào phòng)  → VÀO (ENTER)
//   PIR trước rồi SRF05                                → RA   (EXIT)
// Một lần qua cửa = tối đa một sự kiện hướng (reset sau khi phát). Không ghép được → NONE.
// Có thể sai khi trong nhà đang có người đi lại; ảnh kèm mỗi sự kiện để đối chiếu.
enum class Direction : uint8_t { NONE, ENTER, EXIT };
const char* directionName(Direction d);

// Sau khi phát một hướng, "trơ" (refractory) trong windowMs để nuốt rung dư của 2 cảm biến
// khi người vừa qua — tránh đọc nhầm thành lượt ngược. (Người thứ 2 đi liền trong windowMs sẽ bị bỏ.)
class DirectionDetector {
 public:
  explicit DirectionDetector(uint32_t windowMs) : windowMs_(windowMs) {}
  Direction onSrf05(uint32_t nowMs) { return feed(true, nowMs); }   // khoảng cách khung cửa
  Direction onPir(uint32_t nowMs) { return feed(false, nowMs); }    // PIR trong phòng
  void reset() { pending_ = Pending::None; inRefractory_ = false; }

 private:
  enum class Pending : uint8_t { None, Srf05, Pir };
  Direction feed(bool isSrf05, uint32_t nowMs);
  uint32_t windowMs_;
  Pending pending_ = Pending::None;
  uint32_t pendingMs_ = 0;
  bool inRefractory_ = false;
  uint32_t emitMs_ = 0;
};

// "2026-10-29 14:03:12,DOOR_OPEN,ARMED,/img/1761721392.jpg"
std::string formatLogLine(const char* timestamp, EventType t, bool armed, const char* photoPath);

// Giữ N dòng cuối của một luồng (đọc events.csv để trả /history).
class TailLines {
 public:
  explicit TailLines(size_t n) : n_(n) {}
  void push(const std::string& line);
  std::vector<std::string> lines() const;  // cũ → mới

 private:
  size_t n_;
  size_t next_ = 0;
  std::vector<std::string> buf_;
};

// Theo dõi heartbeat của một đường UART. Chưa từng thấy tín hiệu sau timeout cũng tính là mất.
class LinkWatch {
 public:
  enum class Change : uint8_t { NONE, LOST, RESTORED };
  explicit LinkWatch(uint32_t timeoutMs) : timeoutMs_(timeoutMs) {}
  void seen(uint32_t nowMs) { lastMs_ = nowMs; pending_ = true; }
  Change poll(uint32_t nowMs);  // chỉ trả khác NONE đúng lần trạng thái đổi
  bool up() const { return up_; }

 private:
  uint32_t timeoutMs_;
  uint32_t lastMs_ = 0;
  bool pending_ = false, up_ = false, ever_ = false, reportedNever_ = false;
};

// Giới hạn tần suất thông báo theo từng tên sự kiện (an toàn với tràn millis()).
class EventThrottle {
 public:
  explicit EventThrottle(uint32_t minMs) : minMs_(minMs) {}
  bool allow(const char* name, uint32_t nowMs);

 private:
  uint32_t minMs_;
  std::map<std::string, uint32_t> last_;
};

// Vòng đệm sự kiện gần nhất cho dashboard; toJson() trả mới → cũ.
class ActivityLog {
 public:
  explicit ActivityLog(size_t cap) : cap_(cap) {}
  void push(const char* time, const char* event, const char* kind, const char* photo);
  std::string toJson() const;

 private:
  struct Item { uint32_t seq; std::string time, event, kind, photo; };
  size_t cap_;
  uint32_t seq_ = 0;
  std::vector<Item> items_;  // cũ → mới
};

// Trạng thái Node gửi cho CAM mỗi giây: "ST:<armed>,<siren>,<unoOk>,<pir>,<cm>" (cm = -1: không đo được).
struct SensorState {
  bool armed = false, siren = false, unoOk = false, pir = false;
  int cm = -1;
};
bool parseStatusLine(const char* line, SensorState& out);            // sai định dạng → false, không đổi out
bool parseSensorLine(const char* line, bool& pir, int& cm);          // "S:<pir>,<cm>" từ UNO
const char* eventLabel(const char* event);                           // tên sự kiện → câu tiếng Việt

// Số byte đầu của s[0..len) gửi được trong 1 gói ≤max byte mà không cắt đôi ký tự UTF-8 (BLE gói 20B).
// Ký tự dài hơn max thì cắt cứng max byte để không treo.
size_t utf8ChunkLen(const char* s, size_t len, size_t max);

// Giờ người dùng đặt qua BLE ("YYYY-MM-DD HH:MM[:SS]", giờ địa phương), vì CAM không còn WiFi/NTP.
struct ClockTime { int year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0; };
bool parseClockTime(const char* s, ClockTime& out);                  // sai định dạng/ngoài khoảng → false, không đổi out

// Đóng gói các frame JPEG thành file AVI (MJPEG) trong một buffer có sẵn (PSRAM).
class AviBuilder {
 public:
  AviBuilder(uint8_t* buf, size_t cap, uint16_t width, uint16_t height);
  bool addFrame(const uint8_t* jpg, size_t len);  // false nếu hết chỗ
  size_t finish(uint32_t durationMs);             // trả kích thước file AVI
  uint32_t frames() const { return (uint32_t)sizes_.size(); }
  static const size_t kHeaderSize = 224;          // RIFF + hdrl + LIST movi

 private:
  void put32(size_t off, uint32_t v);
  void put16(size_t off, uint16_t v);
  void putFourcc(size_t off, const char* cc);

  uint8_t* buf_;
  size_t cap_, pos_;
  uint16_t w_, h_;
  uint32_t maxFrame_ = 0;
  std::vector<uint32_t> offsets_, sizes_;
};

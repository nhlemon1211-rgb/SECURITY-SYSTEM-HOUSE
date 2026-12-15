#include "core.h"

#include <stdio.h>
#include <string.h>

const char* eventName(EventType t) {
  switch (t) {
    case EventType::MOTION: return "MOTION";
    case EventType::NEAR: return "NEAR";
    case EventType::DOOR_OPEN: return "DOOR_OPEN";
    case EventType::DOOR_CLOSE: return "DOOR_CLOSE";
    case EventType::ARMED: return "ARMED";
    case EventType::DISARMED: return "DISARMED";
    case EventType::SIREN_ON: return "SIREN_ON";
    case EventType::SIREN_OFF: return "SIREN_OFF";
  }
  return "?";
}

Action EventManager::onEvent(EventType t, uint32_t nowMs) {
  Action a{false, false, false, false};
  switch (t) {
    case EventType::ARMED:
      armed_ = true;
      alerted_ = false;
      a.log = true;
      return a;
    case EventType::DISARMED:
      armed_ = false;
      a.log = true;
      return a;
    case EventType::SIREN_ON:
    case EventType::SIREN_OFF:
      a.log = true;
      return a;
    case EventType::DOOR_OPEN:
    case EventType::DOOR_CLOSE:
      a.log = true;  // lịch sử ra/vào ghi bất kể arm
      a.photo = true;
      break;
    case EventType::MOTION:
    case EventType::NEAR:
      if (!armed_) return a;  // disarmed: chuyển động trong nhà là bình thường
      a.log = true;
      break;
  }
  bool intrusion = armed_ && (t == EventType::MOTION || t == EventType::NEAR || t == EventType::DOOR_OPEN);
  if (intrusion && (!alerted_ || (uint32_t)(nowMs - lastAlertMs_) >= cooldownMs_)) {
    a.alert = a.siren = true;
    alerted_ = true;
    lastAlertMs_ = nowMs;
  }
  return a;
}

bool SirenTimer::active(uint32_t nowMs) {
  if (on_ && (uint32_t)(nowMs - startMs_) >= durMs_) on_ = false;
  return on_;
}

const char* directionName(Direction d) {
  switch (d) {
    case Direction::ENTER: return "ENTER";
    case Direction::EXIT: return "EXIT";
    case Direction::NONE: return "NONE";
  }
  return "?";
}

Direction DirectionDetector::feed(bool isSrf05, uint32_t nowMs) {
  // Trong thời gian trơ: nuốt rung dư của cùng lượt vừa phát.
  if (inRefractory_) {
    if ((uint32_t)(nowMs - emitMs_) <= windowMs_) return Direction::NONE;
    inRefractory_ = false;  // hết trơ → coi như tín hiệu mới
  }
  Pending other = isSrf05 ? Pending::Pir : Pending::Srf05;
  // Cảm biến KIA đã báo trước, và lần này trong cửa sổ → thành một lượt.
  if (pending_ == other && (uint32_t)(nowMs - pendingMs_) <= windowMs_) {
    pending_ = Pending::None;
    inRefractory_ = true;
    emitMs_ = nowMs;
    // SRF05 trước→PIR = VÀO; PIR trước→SRF05 = RA.
    return isSrf05 ? Direction::EXIT : Direction::ENTER;
  }
  pending_ = isSrf05 ? Pending::Srf05 : Pending::Pir;
  pendingMs_ = nowMs;
  return Direction::NONE;
}

std::string formatLogLine(const char* timestamp, EventType t, bool armed, const char* photoPath) {
  std::string s(timestamp);
  s += ',';
  s += eventName(t);
  s += armed ? ",ARMED," : ",DISARMED,";
  if (photoPath) s += photoPath;
  return s;
}

void TailLines::push(const std::string& line) {
  if (n_ == 0) return;
  if (buf_.size() < n_) {
    buf_.push_back(line);
  } else {
    buf_[next_] = line;
    next_ = (next_ + 1) % n_;
  }
}

std::vector<std::string> TailLines::lines() const {
  std::vector<std::string> out;
  for (size_t i = 0; i < buf_.size(); i++) out.push_back(buf_[(next_ + i) % buf_.size()]);
  return out;
}

// ---- AVI (RIFF) MJPEG -------------------------------------------------------
// Bố cục cố định: RIFF(12) LIST hdrl(8+192: avih 64, LIST strl 124) LIST movi(12) = 224 byte.

AviBuilder::AviBuilder(uint8_t* buf, size_t cap, uint16_t width, uint16_t height)
    : buf_(buf), cap_(cap), pos_(kHeaderSize), w_(width), h_(height) {}

void AviBuilder::put32(size_t off, uint32_t v) {
  buf_[off] = v;
  buf_[off + 1] = v >> 8;
  buf_[off + 2] = v >> 16;
  buf_[off + 3] = v >> 24;
}

void AviBuilder::put16(size_t off, uint16_t v) {
  buf_[off] = v;
  buf_[off + 1] = v >> 8;
}

void AviBuilder::putFourcc(size_t off, const char* cc) { memcpy(buf_ + off, cc, 4); }

bool AviBuilder::addFrame(const uint8_t* jpg, size_t len) {
  size_t padded = len + (len & 1);
  size_t idxNeed = 8 + 16 * (sizes_.size() + 1);
  if (pos_ + 8 + padded + idxNeed > cap_) return false;
  putFourcc(pos_, "00dc");
  put32(pos_ + 4, len);
  memcpy(buf_ + pos_ + 8, jpg, len);
  if (len & 1) buf_[pos_ + 8 + len] = 0;
  offsets_.push_back(pos_ - (kHeaderSize - 4));  // tính từ fourcc 'movi'
  sizes_.push_back(len);
  if (len > maxFrame_) maxFrame_ = len;
  pos_ += 8 + padded;
  return true;
}

size_t AviBuilder::finish(uint32_t durationMs) {
  uint32_t n = frames();
  uint32_t usPerFrame = n ? (uint32_t)((uint64_t)durationMs * 1000 / n) : 100000;
  size_t moviEnd = pos_;

  putFourcc(pos_, "idx1");
  put32(pos_ + 4, 16 * n);
  pos_ += 8;
  for (uint32_t i = 0; i < n; i++) {
    putFourcc(pos_, "00dc");
    put32(pos_ + 4, 0x10);  // AVIIF_KEYFRAME
    put32(pos_ + 8, offsets_[i]);
    put32(pos_ + 12, sizes_[i]);
    pos_ += 16;
  }

  memset(buf_, 0, kHeaderSize);
  putFourcc(0, "RIFF");
  put32(4, pos_ - 8);
  putFourcc(8, "AVI ");
  putFourcc(12, "LIST");
  put32(16, 192);
  putFourcc(20, "hdrl");

  putFourcc(24, "avih");
  put32(28, 56);
  put32(32, usPerFrame);
  put32(36, usPerFrame ? (uint32_t)((uint64_t)maxFrame_ * 1000000 / usPerFrame) : 0);
  put32(44, 0x10);  // AVIF_HASINDEX
  put32(48, n);
  put32(56, 1);     // 1 stream
  put32(60, maxFrame_);
  put32(64, w_);
  put32(68, h_);

  putFourcc(88, "LIST");
  put32(92, 116);
  putFourcc(96, "strl");
  putFourcc(100, "strh");
  put32(104, 56);
  putFourcc(108, "vids");
  putFourcc(112, "MJPG");
  put32(128, usPerFrame);  // dwScale
  put32(132, 1000000);     // dwRate → fps = rate/scale
  put32(140, n);
  put32(144, maxFrame_);
  put32(148, 0xFFFFFFFF);  // dwQuality mặc định
  put16(160, w_);          // rcFrame right/bottom
  put16(162, h_);

  putFourcc(164, "strf");
  put32(168, 40);
  put32(172, 40);
  put32(176, w_);
  put32(180, h_);
  put16(184, 1);
  put16(186, 24);
  putFourcc(188, "MJPG");
  put32(192, (uint32_t)w_ * h_ * 3);

  putFourcc(212, "LIST");
  put32(216, moviEnd - 220);
  putFourcc(220, "movi");
  return pos_;
}

LinkWatch::Change LinkWatch::poll(uint32_t nowMs) {
  if (pending_) {
    pending_ = false;
    ever_ = true;
    if (!up_) {
      up_ = true;
      return Change::RESTORED;
    }
    return Change::NONE;
  }
  if (up_ && (uint32_t)(nowMs - lastMs_) >= timeoutMs_) {
    up_ = false;
    return Change::LOST;
  }
  if (!ever_ && !reportedNever_ && nowMs >= timeoutMs_) {
    reportedNever_ = true;
    return Change::LOST;
  }
  return Change::NONE;
}

bool EventThrottle::allow(const char* name, uint32_t nowMs) {
  auto it = last_.find(name);
  if (it != last_.end() && (uint32_t)(nowMs - it->second) < minMs_) return false;
  last_[name] = nowMs;
  return true;
}

void ActivityLog::push(const char* time, const char* event, const char* kind, const char* photo) {
  if (items_.size() == cap_) items_.erase(items_.begin());
  items_.push_back({++seq_, time, event, kind, photo});
}

static void jsonString(std::string& out, const std::string& s) {
  out += '"';
  for (unsigned char c : s) {
    if (c == '"' || c == '\\') {
      out += '\\';
      out += (char)c;
    } else if (c < 0x20) {
      char u[7];
      snprintf(u, sizeof u, "\\u%04x", c);
      out += u;
    } else {
      out += (char)c;
    }
  }
  out += '"';
}

std::string ActivityLog::toJson() const {
  std::string o = "[";
  for (size_t i = items_.size(); i-- > 0;) {
    const Item& it = items_[i];
    if (i + 1 != items_.size()) o += ',';
    o += "{\"seq\":" + std::to_string(it.seq) + ",\"t\":";
    jsonString(o, it.time);
    o += ",\"ev\":";
    jsonString(o, it.event);
    o += ",\"kind\":";
    jsonString(o, it.kind);
    o += ",\"photo\":";
    jsonString(o, it.photo);
    o += '}';
  }
  return o + "]";
}

static bool isBit(int v) { return v == 0 || v == 1; }

bool parseStatusLine(const char* line, SensorState& out) {
  int a, s, u, p, cm, end = 0;
  if (sscanf(line, "ST:%d,%d,%d,%d,%d%n", &a, &s, &u, &p, &cm, &end) != 5 || line[end] != 0) return false;
  if (!isBit(a) || !isBit(s) || !isBit(u) || !isBit(p)) return false;
  out.armed = a;
  out.siren = s;
  out.unoOk = u;
  out.pir = p;
  out.cm = cm;
  return true;
}

bool parseSensorLine(const char* line, bool& pir, int& cm) {
  int p, c, end = 0;
  if (sscanf(line, "S:%d,%d%n", &p, &c, &end) != 2 || line[end] != 0 || !isBit(p)) return false;
  pir = p;
  cm = c;
  return true;
}

const char* eventLabel(const char* event) {
  if (!strcmp(event, "MOTION")) return "Phát hiện chuyển động (PIR)";
  if (!strcmp(event, "NEAR")) return "Có người lại gần (siêu âm)";
  if (!strcmp(event, "ENTER")) return "Có người đi vào";
  if (!strcmp(event, "EXIT")) return "Có người đi ra";
  if (!strcmp(event, "ARMED")) return "Đã BẬT báo động";
  if (!strcmp(event, "DISARMED")) return "Đã TẮT báo động";
  if (!strcmp(event, "SIREN_ON")) return "Còi đang hú";
  if (!strcmp(event, "SIREN_OFF")) return "Còi đã tắt";
  if (!strcmp(event, "UNO_LOST")) return "Mất liên lạc cảm biến (UNO)";
  if (!strcmp(event, "UNO_OK")) return "Cảm biến (UNO) đã kết nối";
  if (!strcmp(event, "NODE_LOST")) return "Mất liên lạc NodeMCU";
  if (!strcmp(event, "NODE_OK")) return "NodeMCU đã kết nối";
  if (!strcmp(event, "CAM_LOST")) return "Mất liên lạc ESP32-CAM";
  if (!strcmp(event, "CAM_OK")) return "ESP32-CAM đã kết nối";
  return event;
}

bool parseClockTime(const char* s, ClockTime& out) {
  if (!s) return false;
  ClockTime t;
  int n = 0;
  int got = sscanf(s, "%d-%d-%d %d:%d%n:%d%n", &t.year, &t.month, &t.day, &t.hour, &t.minute, &n, &t.second, &n);
  if (got < 5 || s[n] != 0) return false;
  if (got == 5) t.second = 0;
  static const int mdays[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (t.year < 2024 || t.year > 2099 || t.month < 1 || t.month > 12) return false;
  if (t.day < 1 || t.day > mdays[t.month - 1]) return false;
  if (t.hour < 0 || t.hour > 23 || t.minute < 0 || t.minute > 59 || t.second < 0 || t.second > 59) return false;
  out = t;
  return true;
}

size_t utf8ChunkLen(const char* s, size_t len, size_t max) {
  if (len <= max) return len;
  size_t n = max;
  while (n > 0 && ((uint8_t)s[n] & 0xC0) == 0x80) n--;  // s[n] là byte nối → lùi về đầu ký tự
  return n ? n : max;
}

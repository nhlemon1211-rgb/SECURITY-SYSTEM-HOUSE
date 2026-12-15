#include <string.h>
#include <unity.h>

#include "core.h"
#include "pir_filter.h"

void setUp() {}
void tearDown() {}

static uint32_t rd32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

void test_disarmed_motion_is_ignored() {
  EventManager em(60000);
  Action a = em.onEvent(EventType::MOTION, 1000);
  TEST_ASSERT_FALSE(a.log);
  TEST_ASSERT_FALSE(a.alert);
  TEST_ASSERT_FALSE(a.siren);
}

void test_door_always_logged_with_photo() {
  EventManager em(60000);
  Action a = em.onEvent(EventType::DOOR_OPEN, 1000);
  TEST_ASSERT_TRUE(a.log);
  TEST_ASSERT_TRUE(a.photo);
  TEST_ASSERT_FALSE(a.alert);  // disarmed: chỉ ghi lịch sử
  a = em.onEvent(EventType::DOOR_CLOSE, 2000);
  TEST_ASSERT_TRUE(a.log);
  TEST_ASSERT_FALSE(a.alert);
}

void test_armed_intrusion_alerts_and_sirens() {
  EventManager em(60000);
  em.setArmed(true);
  Action a = em.onEvent(EventType::MOTION, 1000);
  TEST_ASSERT_TRUE(a.log);
  TEST_ASSERT_TRUE(a.alert);
  TEST_ASSERT_TRUE(a.siren);
  a = em.onEvent(EventType::DOOR_OPEN, 2000);
  TEST_ASSERT_TRUE(a.log);    // vẫn ghi lịch sử
  TEST_ASSERT_FALSE(a.alert); // nhưng trong cooldown
}

void test_cooldown_expires_and_survives_millis_wrap() {
  EventManager em(60000);
  em.setArmed(true);
  TEST_ASSERT_TRUE(em.onEvent(EventType::MOTION, 0xFFFFF000u).alert);
  TEST_ASSERT_FALSE(em.onEvent(EventType::MOTION, 0x00001000u).alert);  // 8s sau, qua tràn
  TEST_ASSERT_TRUE(em.onEvent(EventType::MOTION, 0x00001000u + 60000).alert);
}

void test_rearm_resets_cooldown() {
  EventManager em(60000);
  em.setArmed(true);
  em.onEvent(EventType::MOTION, 1000);
  em.setArmed(false);
  em.setArmed(true);
  TEST_ASSERT_TRUE(em.onEvent(EventType::MOTION, 2000).alert);
}

void test_door_close_never_alerts() {
  EventManager em(60000);
  em.setArmed(true);
  TEST_ASSERT_FALSE(em.onEvent(EventType::DOOR_CLOSE, 1000).alert);
}

void test_siren_timer() {
  SirenTimer s;
  TEST_ASSERT_FALSE(s.active(0));
  s.start(0xFFFFFF00u, 30000);
  TEST_ASSERT_TRUE(s.active(0x00000100u));
  TEST_ASSERT_FALSE(s.active(0xFFFFFF00u + 30000));
  TEST_ASSERT_FALSE(s.active(0xFFFFFF00u + 1));  // đã tự tắt, không bật lại
  s.start(0, 30000);
  s.stop();
  TEST_ASSERT_FALSE(s.active(1));
}

void test_log_line_format() {
  TEST_ASSERT_EQUAL_STRING("2026-10-29 14:03:12,DOOR_OPEN,ARMED,/img/1.jpg",
                           formatLogLine("2026-10-29 14:03:12", EventType::DOOR_OPEN, true, "/img/1.jpg").c_str());
  TEST_ASSERT_EQUAL_STRING("2026-10-29 14:03:12,DOOR_CLOSE,DISARMED,",
                           formatLogLine("2026-10-29 14:03:12", EventType::DOOR_CLOSE, false, nullptr).c_str());
}

void test_tail_lines() {
  TailLines t(3);
  t.push("a");
  t.push("b");
  TEST_ASSERT_EQUAL(2, t.lines().size());
  t.push("c");
  t.push("d");
  t.push("e");
  auto l = t.lines();
  TEST_ASSERT_EQUAL(3, l.size());
  TEST_ASSERT_EQUAL_STRING("c", l[0].c_str());
  TEST_ASSERT_EQUAL_STRING("e", l[2].c_str());
}

void test_avi_structure() {
  static uint8_t buf[4096];
  AviBuilder avi(buf, sizeof(buf), 640, 480);
  const uint8_t f1[5] = {0xFF, 0xD8, 1, 0xFF, 0xD9};  // lẻ → phải pad
  const uint8_t f2[6] = {0xFF, 0xD8, 1, 2, 0xFF, 0xD9};
  TEST_ASSERT_TRUE(avi.addFrame(f1, sizeof f1));
  TEST_ASSERT_TRUE(avi.addFrame(f2, sizeof f2));
  size_t n = avi.finish(1000);

  TEST_ASSERT_EQUAL_MEMORY("RIFF", buf, 4);
  TEST_ASSERT_EQUAL_UINT32(n - 8, rd32(buf + 4));
  TEST_ASSERT_EQUAL_MEMORY("AVI ", buf + 8, 4);
  TEST_ASSERT_EQUAL_MEMORY("avih", buf + 24, 4);
  TEST_ASSERT_EQUAL_UINT32(500000, rd32(buf + 32));  // 2 frame / 1s
  TEST_ASSERT_EQUAL_UINT32(2, rd32(buf + 48));       // dwTotalFrames
  TEST_ASSERT_EQUAL_UINT32(640, rd32(buf + 64));
  TEST_ASSERT_EQUAL_MEMORY("MJPG", buf + 112, 4);  // strh.fccHandler

  // movi: frame 1 tại 224, size 5, pad 1 → frame 2 tại 224+8+6
  TEST_ASSERT_EQUAL_MEMORY("movi", buf + 220, 4);
  TEST_ASSERT_EQUAL_MEMORY("00dc", buf + 224, 4);
  TEST_ASSERT_EQUAL_UINT32(5, rd32(buf + 228));
  TEST_ASSERT_EQUAL_MEMORY("00dc", buf + 238, 4);
  size_t idx = 238 + 8 + 6;
  TEST_ASSERT_EQUAL_UINT32(idx - 220, rd32(buf + 216));  // LIST movi size
  TEST_ASSERT_EQUAL_MEMORY("idx1", buf + idx, 4);
  TEST_ASSERT_EQUAL_UINT32(32, rd32(buf + idx + 4));
  TEST_ASSERT_EQUAL_UINT32(4, rd32(buf + idx + 16));   // offset frame 1 tính từ 'movi'
  TEST_ASSERT_EQUAL_UINT32(18, rd32(buf + idx + 32));  // offset frame 2
  TEST_ASSERT_EQUAL(idx + 8 + 32, n);
}

void test_avi_rejects_when_full() {
  static uint8_t buf[300];
  AviBuilder avi(buf, sizeof(buf), 320, 240);
  uint8_t f[40] = {0};
  TEST_ASSERT_TRUE(avi.addFrame(f, sizeof f));  // 224+48+8+16+... vừa
  TEST_ASSERT_FALSE(avi.addFrame(f, sizeof f));
  TEST_ASSERT_EQUAL(1, avi.frames());
}

void test_direction_enter_srf05_then_pir() {
  DirectionDetector d(2000);
  TEST_ASSERT_EQUAL(Direction::NONE, d.onSrf05(1000));       // khung cửa báo trước
  TEST_ASSERT_EQUAL(Direction::ENTER, d.onPir(1500));        // PIR theo sau trong cửa sổ → VÀO
}

void test_direction_exit_pir_then_srf05() {
  DirectionDetector d(2000);
  TEST_ASSERT_EQUAL(Direction::NONE, d.onPir(1000));         // PIR trong phòng báo trước
  TEST_ASSERT_EQUAL(Direction::EXIT, d.onSrf05(1800));       // SRF05 theo sau → RA
}

void test_direction_window_too_slow_is_none() {
  DirectionDetector d(2000);
  d.onSrf05(1000);
  TEST_ASSERT_EQUAL(Direction::NONE, d.onPir(4000));         // 3s > cửa sổ 2s → không ghép
}

void test_direction_one_passage_one_event() {
  DirectionDetector d(2000);
  d.onSrf05(1000);
  TEST_ASSERT_EQUAL(Direction::ENTER, d.onPir(1500));
  TEST_ASSERT_EQUAL(Direction::NONE, d.onPir(1600));         // PIR rung tiếp không tạo thêm sự kiện
  TEST_ASSERT_EQUAL(Direction::NONE, d.onSrf05(1700));       // đã reset sau khi phát
}

void test_direction_same_sensor_repeat_no_pair() {
  DirectionDetector d(2000);
  TEST_ASSERT_EQUAL(Direction::NONE, d.onPir(1000));
  TEST_ASSERT_EQUAL(Direction::NONE, d.onPir(1500));         // 2 lần PIR không phải ra/vào
}

void test_direction_survives_millis_wrap() {
  DirectionDetector d(2000);
  d.onSrf05(0xFFFFFC00u);                                     // ngay trước khi millis() tràn
  // elapsed = (uint32_t)(0x200 - 0xFFFFFC00) = 0x600 = 1536ms <= 2000 → vẫn ghép VÀO
  TEST_ASSERT_EQUAL(Direction::ENTER, d.onPir(0x00000200u));
}

void test_near_armed_alerts_and_sirens() {
  EventManager em(60000);
  em.setArmed(true);
  Action a = em.onEvent(EventType::NEAR, 1000);
  TEST_ASSERT_TRUE(a.log);
  TEST_ASSERT_TRUE(a.alert);
  TEST_ASSERT_TRUE(a.siren);
}

void test_near_disarmed_is_silent() {
  EventManager em(60000);
  Action a = em.onEvent(EventType::NEAR, 1000);
  TEST_ASSERT_FALSE(a.log);
  TEST_ASSERT_FALSE(a.alert);
  TEST_ASSERT_FALSE(a.siren);
}

void test_near_and_motion_share_cooldown() {  // một người kích cả 2 cảm biến = 1 cảnh báo
  EventManager em(60000);
  em.setArmed(true);
  TEST_ASSERT_TRUE(em.onEvent(EventType::NEAR, 1000).alert);
  Action a = em.onEvent(EventType::MOTION, 2000);
  TEST_ASSERT_FALSE(a.alert);
  TEST_ASSERT_TRUE(a.log);
}

void test_link_never_seen_reports_lost_once() {  // UART đứt ngay từ lúc khởi động cũng phải báo
  LinkWatch w(5000);
  TEST_ASSERT_EQUAL(LinkWatch::Change::NONE, w.poll(4999));
  TEST_ASSERT_EQUAL(LinkWatch::Change::LOST, w.poll(5000));
  TEST_ASSERT_EQUAL(LinkWatch::Change::NONE, w.poll(9000));
  TEST_ASSERT_FALSE(w.up());
}

void test_link_lost_and_restored() {
  LinkWatch w(5000);
  w.seen(1000);
  TEST_ASSERT_EQUAL(LinkWatch::Change::RESTORED, w.poll(1000));
  TEST_ASSERT_TRUE(w.up());
  w.seen(2000);
  TEST_ASSERT_EQUAL(LinkWatch::Change::NONE, w.poll(6999));
  TEST_ASSERT_EQUAL(LinkWatch::Change::LOST, w.poll(7000));
  TEST_ASSERT_EQUAL(LinkWatch::Change::NONE, w.poll(8000));
  w.seen(9000);
  TEST_ASSERT_EQUAL(LinkWatch::Change::RESTORED, w.poll(9000));
}

void test_link_survives_millis_wrap() {
  LinkWatch w(5000);
  w.seen(0xFFFFFF00u);
  w.poll(0xFFFFFF00u);
  TEST_ASSERT_EQUAL(LinkWatch::Change::NONE, w.poll(0x00000100u));  // mới 512ms
  TEST_ASSERT_EQUAL(LinkWatch::Change::LOST, w.poll(0x00001400u));
}

void test_throttle_per_event_and_wrap() {
  EventThrottle t(30000);
  TEST_ASSERT_TRUE(t.allow("MOTION", 0xFFFFF000u));
  TEST_ASSERT_FALSE(t.allow("MOTION", 0xFFFFF001u));
  TEST_ASSERT_TRUE(t.allow("ENTER", 0xFFFFF002u));  // tên khác không bị chặn lây
  TEST_ASSERT_FALSE(t.allow("MOTION", 0x00000100u));
  TEST_ASSERT_TRUE(t.allow("MOTION", 0x00007000u));
}

void test_activity_json_newest_first_and_capped() {
  ActivityLog log(2);
  log.push("t1", "A", "alert", "");
  log.push("t2", "B", "info", "/img/b.jpg");
  log.push("t3", "C", "sys", "");
  TEST_ASSERT_EQUAL_STRING(
      "[{\"seq\":3,\"t\":\"t3\",\"ev\":\"C\",\"kind\":\"sys\",\"photo\":\"\"},"
      "{\"seq\":2,\"t\":\"t2\",\"ev\":\"B\",\"kind\":\"info\",\"photo\":\"/img/b.jpg\"}]",
      log.toJson().c_str());
}

void test_activity_json_empty_and_escaped() {  // dòng UART nhiễu không được làm hỏng JSON
  ActivityLog log(4);
  TEST_ASSERT_EQUAL_STRING("[]", log.toJson().c_str());
  log.push("t", "a\"b\\c\n\x01", "info", "");
  TEST_ASSERT_EQUAL_STRING("[{\"seq\":1,\"t\":\"t\",\"ev\":\"a\\\"b\\\\c\\u000a\\u0001\",\"kind\":\"info\",\"photo\":\"\"}]",
                           log.toJson().c_str());
}

void test_parse_status_line() {
  SensorState st;
  TEST_ASSERT_TRUE(parseStatusLine("ST:1,0,1,1,42", st));
  TEST_ASSERT_TRUE(st.armed);
  TEST_ASSERT_FALSE(st.siren);
  TEST_ASSERT_TRUE(st.unoOk);
  TEST_ASSERT_TRUE(st.pir);
  TEST_ASSERT_EQUAL(42, st.cm);
  TEST_ASSERT_TRUE(parseStatusLine("ST:0,1,0,0,-1", st));
  TEST_ASSERT_EQUAL(-1, st.cm);
  TEST_ASSERT_FALSE(st.armed);
}

void test_parse_status_rejects_noise() {  // giữ nguyên state cũ khi dòng hỏng
  SensorState st;
  st.cm = 7;
  TEST_ASSERT_FALSE(parseStatusLine("ST:1,0,1", st));
  TEST_ASSERT_FALSE(parseStatusLine("ST:1,0,1,1,42x", st));
  TEST_ASSERT_FALSE(parseStatusLine("ST:2,0,1,1,42", st));
  TEST_ASSERT_FALSE(parseStatusLine("XX:1,0,1,1,42", st));
  TEST_ASSERT_EQUAL(7, st.cm);
}

void test_parse_clock_time() {
  ClockTime t;
  TEST_ASSERT_TRUE(parseClockTime("2026-11-13 12:30:05", t));
  TEST_ASSERT_EQUAL(2026, t.year); TEST_ASSERT_EQUAL(11, t.month); TEST_ASSERT_EQUAL(13, t.day);
  TEST_ASSERT_EQUAL(12, t.hour); TEST_ASSERT_EQUAL(30, t.minute); TEST_ASSERT_EQUAL(5, t.second);
  TEST_ASSERT_TRUE(parseClockTime("2026-1-2 7:05", t));  // giây không bắt buộc
  TEST_ASSERT_EQUAL(1, t.month); TEST_ASSERT_EQUAL(7, t.hour); TEST_ASSERT_EQUAL(0, t.second);
}

void test_parse_clock_time_rejects_bad() {
  ClockTime t;
  t.year = 1;
  TEST_ASSERT_FALSE(parseClockTime("", t));
  TEST_ASSERT_FALSE(parseClockTime("12:30", t));
  TEST_ASSERT_FALSE(parseClockTime("2026-13-01 10:00", t));
  TEST_ASSERT_FALSE(parseClockTime("2026-11-32 10:00", t));
  TEST_ASSERT_FALSE(parseClockTime("2026-11-13 24:00", t));
  TEST_ASSERT_FALSE(parseClockTime("2026-11-13 10:60", t));
  TEST_ASSERT_FALSE(parseClockTime("2023-11-13 10:00", t));  // trước 2024 = chưa đặt giờ
  TEST_ASSERT_FALSE(parseClockTime("2026-11-13 10:00 rac", t));
  TEST_ASSERT_EQUAL(1, t.year);  // sai định dạng thì không đổi out
}

void test_utf8_chunk_never_splits_char() {
  TEST_ASSERT_EQUAL(5, utf8ChunkLen("hello", 5, 20));
  TEST_ASSERT_EQUAL(3, utf8ChunkLen("hello", 5, 3));
  const char* v = "aĐb";  // Đ = 2 byte (C4 90)
  TEST_ASSERT_EQUAL(1, utf8ChunkLen(v, 4, 2));  // cắt giữa Đ → lùi về trước Đ
  TEST_ASSERT_EQUAL(3, utf8ChunkLen(v, 4, 3));
  const char* e = "\xF0\x9F\x9A\xA8x";  // emoji 4 byte + x
  TEST_ASSERT_EQUAL(4, utf8ChunkLen(e, 5, 4));
  TEST_ASSERT_EQUAL(3, utf8ChunkLen(e, 5, 3));  // ký tự dài hơn cả gói: cắt cứng, không treo
  TEST_ASSERT_EQUAL(0, utf8ChunkLen("", 0, 20));
}

void test_parse_sensor_line() {
  bool pir = false;
  int cm = 0;
  TEST_ASSERT_TRUE(parseSensorLine("S:1,135", pir, cm));
  TEST_ASSERT_TRUE(pir);
  TEST_ASSERT_EQUAL(135, cm);
  TEST_ASSERT_TRUE(parseSensorLine("S:0,-1", pir, cm));
  TEST_ASSERT_FALSE(pir);
  TEST_ASSERT_EQUAL(-1, cm);
  TEST_ASSERT_FALSE(parseSensorLine("S:9,1", pir, cm));
  TEST_ASSERT_FALSE(parseSensorLine("S:1", pir, cm));
}

void test_event_label() {
  TEST_ASSERT_EQUAL_STRING("Phát hiện chuyển động (PIR)", eventLabel("MOTION"));
  TEST_ASSERT_EQUAL_STRING("Có người lại gần (siêu âm)", eventLabel("NEAR"));
  TEST_ASSERT_EQUAL_STRING("Có người đi vào", eventLabel("ENTER"));
  TEST_ASSERT_EQUAL_STRING("Có người đi ra", eventLabel("EXIT"));
  TEST_ASSERT_EQUAL_STRING("Mất liên lạc cảm biến (UNO)", eventLabel("UNO_LOST"));
  TEST_ASSERT_EQUAL_STRING("Mất liên lạc ESP32-CAM", eventLabel("CAM_LOST"));
  TEST_ASSERT_EQUAL_STRING("ESP32-CAM đã kết nối", eventLabel("CAM_OK"));
  TEST_ASSERT_EQUAL_STRING("LA", eventLabel("LA"));  // lạ thì giữ nguyên, không mất thông tin
}

// Nhiễu đo thật 2026-11-02: PIR đảo ~15 lần/giây.
void test_pir_flapping_never_fires() {
  PirFilter f(300, 5000);
  bool raw = false;
  for (uint32_t t = 0; t < 10000; t += 30) {
    if (t % 60 == 0) raw = !raw;
    TEST_ASSERT_FALSE(f.update(raw, t));
  }
  TEST_ASSERT_FALSE(f.level());
}

void test_pir_stable_high_fires_once() {
  PirFilter f(300, 5000);
  TEST_ASSERT_FALSE(f.update(true, 1000));
  TEST_ASSERT_FALSE(f.update(true, 1299));
  TEST_ASSERT_TRUE(f.update(true, 1300));
  TEST_ASSERT_TRUE(f.level());
  TEST_ASSERT_FALSE(f.update(true, 2000));
}

void test_pir_min_gap_between_events() {
  PirFilter f(300, 5000);
  f.update(true, 1000);
  TEST_ASSERT_TRUE(f.update(true, 1300));
  f.update(false, 1400);
  f.update(false, 1700);
  TEST_ASSERT_FALSE(f.level());
  f.update(true, 2000);
  TEST_ASSERT_FALSE(f.update(true, 2300));  // chưa đủ 5s từ lần báo trước
  TEST_ASSERT_TRUE(f.level());              // mức vẫn phản ánh tín hiệu
  f.update(false, 2400);
  f.update(false, 2700);
  f.update(true, 6000);
  TEST_ASSERT_TRUE(f.update(true, 6300));
}

void test_pir_survives_millis_wrap() {
  PirFilter f(300, 5000);
  f.update(true, 0xFFFFFF00UL);
  TEST_ASSERT_TRUE(f.update(true, 0xFFFFFF00UL + 300));  // tràn qua 0
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_disarmed_motion_is_ignored);
  RUN_TEST(test_door_always_logged_with_photo);
  RUN_TEST(test_armed_intrusion_alerts_and_sirens);
  RUN_TEST(test_cooldown_expires_and_survives_millis_wrap);
  RUN_TEST(test_rearm_resets_cooldown);
  RUN_TEST(test_door_close_never_alerts);
  RUN_TEST(test_siren_timer);
  RUN_TEST(test_log_line_format);
  RUN_TEST(test_tail_lines);
  RUN_TEST(test_avi_structure);
  RUN_TEST(test_avi_rejects_when_full);
  RUN_TEST(test_direction_enter_srf05_then_pir);
  RUN_TEST(test_direction_exit_pir_then_srf05);
  RUN_TEST(test_direction_window_too_slow_is_none);
  RUN_TEST(test_direction_one_passage_one_event);
  RUN_TEST(test_direction_same_sensor_repeat_no_pair);
  RUN_TEST(test_direction_survives_millis_wrap);
  RUN_TEST(test_near_armed_alerts_and_sirens);
  RUN_TEST(test_near_disarmed_is_silent);
  RUN_TEST(test_near_and_motion_share_cooldown);
  RUN_TEST(test_link_never_seen_reports_lost_once);
  RUN_TEST(test_link_lost_and_restored);
  RUN_TEST(test_link_survives_millis_wrap);
  RUN_TEST(test_throttle_per_event_and_wrap);
  RUN_TEST(test_activity_json_newest_first_and_capped);
  RUN_TEST(test_activity_json_empty_and_escaped);
  RUN_TEST(test_parse_status_line);
  RUN_TEST(test_parse_status_rejects_noise);
  RUN_TEST(test_parse_sensor_line);
  RUN_TEST(test_utf8_chunk_never_splits_char);
  RUN_TEST(test_parse_clock_time);
  RUN_TEST(test_parse_clock_time_rejects_bad);
  RUN_TEST(test_event_label);
  RUN_TEST(test_pir_flapping_never_fires);
  RUN_TEST(test_pir_stable_high_fires_once);
  RUN_TEST(test_pir_min_gap_between_events);
  RUN_TEST(test_pir_survives_millis_wrap);
  return UNITY_END();
}

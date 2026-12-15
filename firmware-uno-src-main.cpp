// Arduino UNO — NÚT 5V (slave I/O). Đọc PIR + SRF05, gửi cạnh lên cho NodeMCU;
// nhận lệnh còi + dòng 1 LCD từ NodeMCU. Dòng 2 LCD tự hiện PIR + khoảng cách.
// Protocol: docs/PROTOCOL.md. Pin: docs/WIRING.md. UART SoftwareSerial 9600 ↔ NodeMCU.
#include <Arduino.h>
#include <LiquidCrystal.h>
#include <SoftwareSerial.h>

#include "pir_filter.h"

#define PIN_LINK_RX 2   // ← NodeMCU P27 (TX1)
#define PIN_LINK_TX 3   // → R1/R2 chia áp → NodeMCU P26 (RX1)
#define PIN_PIR     4
#define PIN_TRIG    5
#define PIN_ECHO    6
#define PIN_BUZZER  A0  // → R3 1k → base Q1 (NPN), active HIGH

// SRF05: vật coi như "đi qua khung cửa" khi khoảng cách nằm trong dải DOOR_MIN_CM..DOOR_CM.
#ifdef STANDALONE_DEMO
#define PROX_MIN_CM     1
#define PROX_ON_COUNT   2
#define PROX_CM         10    // demo 1 board: vật trong 10cm trước SRF05 → còi kêu tại chỗ
#define DOOR_MIN_CM     2
#define DOOR_CM         120
#define PROX_MISS_LIMIT 5     // số lần -1 liên tiếp coi là vật đã đi
#else
// Bản 3 board: chỉ tính vật lướt qua trong dải 20–30cm (W chốt 2026-11-02). Gần hơn hay xa hơn đều bỏ qua.
#define PROX_MIN_CM     20
#define PROX_ON_COUNT   1     // lướt nhanh chỉ kịp 1 lần đo 60ms (đo 2026-11-02: DOOR=4, NEAR=0 khi còn cần 2)
#define PROX_CM         30
#define DOOR_MIN_CM     20
#define DOOR_CM         30
#define PROX_MISS_LIMIT 50    // ~3s: clone SRF05 hay trả -1 xen giữa, kết thúc sớm sẽ gửi NEAR lặp thành báo giả
#endif
#define DOOR_REFRACT_MS 600   // trơ sau mỗi lần báo DOOR, nuốt rung
#define BUZZER_SAFETY_MS 60000UL  // tự tắt còi nếu mất lệnh BUZ:0
#define STATUS_MS        1000UL   // S:<pir>,<cm> gửi Node, kiêm heartbeat
#define WARMUP_MS        30000UL  // sau boot chưa báo PIR/NEAR, tránh hú nhầm khi vừa cấp nguồn
#define SIREN_BEEP_MS    150      // nhịp hú khi Node bật còi
#define LCD_RESYNC_SIREN_MS 2000UL
#define LCD_RESYNC_IDLE_MS  30000UL
#define PIR_STABLE_MS    300UL    // tín hiệu phải giữ nguyên ngần này mới tính (nhiễu đo được <200ms)
#define PIR_MIN_GAP_MS   5000UL   // 2 lần báo PIR cách nhau tối thiểu

LiquidCrystal lcd(7, 8, 9, 10, 11, 12);  // RS, E, D4..D7
SoftwareSerial link(PIN_LINK_RX, PIN_LINK_TX);

static char rx[20];
static char lcdLine1[17] = "";
static uint8_t rxLen = 0;
static PirFilter pirFilter(PIR_STABLE_MS, PIR_MIN_GAP_MS);
static bool inBeam = false;
static unsigned long doorRefractUntil = 0;
static bool buzzerOn = false;
static unsigned long buzzerOffAt = 0;
static bool proxAlarm = false;       // báo động cận cảnh (SRF05 ≤ PROX_CM) đang kích
static bool motionAlarm = false;     // báo động chuyển động (PIR mức cao) đang kích
static long lastCm = -1;
#define BEEP_MS        200            // bíp khoảng cách (chậm)
#define MOTION_BEEP_MS 90             // bíp chuyển động (nhanh, dồn dập)

static long distanceCm() {
  // Clone HY-SRF05 giữ Echo HIGH khi không có vọng → pulseIn timeout trả 0 → -1.
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long us = pulseIn(PIN_ECHO, HIGH, 30000UL);  // timeout ~5m
  return us ? (long)(us / 58) : -1;
}

static void setBuzzer(bool on) {
  if (on != buzzerOn) digitalWrite(PIN_BUZZER, on ? HIGH : LOW);  // BUZ:1 lặp lại không làm vấp nhịp hú
  buzzerOn = on;
  if (on) buzzerOffAt = millis() + BUZZER_SAFETY_MS;
}

static void handleLine() {
  if (strcmp(rx, "BUZ:1") == 0) {
    setBuzzer(true);
  } else if (strcmp(rx, "BUZ:0") == 0) {
    setBuzzer(false);
  } else if (strncmp(rx, "L1:", 3) == 0) {
    // SoftwareSerial bán song công nên dòng có thể méo: bỏ qua, Node gửi lại sau vài giây.
    for (const char* p = rx + 3; *p; p++)
      if (*p < 0x20 || *p > 0x7E) return;
    if (strcmp(rx + 3, lcdLine1) == 0) return;
    strncpy(lcdLine1, rx + 3, sizeof lcdLine1 - 1);
    lcd.setCursor(0, 0);
    lcd.print("                ");  // xoá dòng 1
    lcd.setCursor(0, 0);
    lcd.print(rx + 3);
  }
}

void setup() {
  Serial.begin(115200);
  link.begin(9600);
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  lcd.begin(16, 2);
  lcd.print("Security Cam");
  lcd.setCursor(0, 1);
  lcd.print("khoi dong...");
  Serial.println(F("=== UNO node 5V === PIR D4, SRF05 D5/D6, LCD D7-12, coi A0, link D2/D3"));
  link.println(F("HELLO UNO"));
}

void loop() {
  // 0) Test còi trực tiếp qua USB (COM4): gõ 'B'/'1' = bật, 'b'/'0' = tắt. Bỏ qua Node.
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'B' || c == '1') { setBuzzer(true); Serial.println(F("BUZZER ON")); }
    else if (c == 'b' || c == '0') { setBuzzer(false); Serial.println(F("BUZZER OFF")); }
  }

  // 1) Nhận lệnh từ NodeMCU
  while (link.available()) {
    char c = link.read();
    if (c == '\n') {
      rx[rxLen] = 0;
      if (rxLen) {
        // BUZ và L1 lặp định kỳ, không in kẻo ngập log
        if (strncmp(rx, "BUZ:", 4) != 0 && !(strncmp(rx, "L1:", 3) == 0 && strcmp(rx + 3, lcdLine1) == 0)) {
          Serial.print(F("[NODE] "));
          Serial.println(rx);
        }
        handleLine();
      }
      rxLen = 0;
    } else if (c != '\r' && rxLen < sizeof(rx) - 1) {
      rx[rxLen++] = c;
    }
  }

  // 2) An toàn còi: tự tắt nếu quá lâu không có BUZ:0
  if (buzzerOn && (long)(millis() - buzzerOffAt) >= 0) setBuzzer(false);

  // 3) PIR: cạnh lên → gửi Node; mức cao → báo động chuyển động (còi bíp suốt khi PIR=1, về 0 thì tắt).
  bool pirEdge = pirFilter.update(digitalRead(PIN_PIR), millis());
  bool pir = pirFilter.level();
  bool warmedUp = millis() >= WARMUP_MS;
  if (pirEdge && warmedUp) {
    link.println(F("PIR"));
    Serial.println(F("TX PIR"));
  }
  if (pir != motionAlarm) {
    motionAlarm = pir;
    Serial.println(pir ? F("PIR 0->1 : CHUYEN DONG") : F("PIR 1->0 : het"));
  }

  // 4) SRF05: đo định kỳ, báo DOOR khi vật đi vào vùng khung cửa (cạnh vào)
  static unsigned long lastPing = 0;
  if (millis() - lastPing >= 60) {
    lastPing = millis();
    long cm = distanceCm();
    lastCm = cm;

    // Vật trong PROX_CM trước SRF05: bản 3 board gửi NEAR 1 lần, bản demo kêu tại chỗ.
    // Chống dội: BẬT sau PROX_ON_COUNT lần đo liên tiếp trong tầm; TẮT chỉ sau 5 lần liên tiếp ra ngoài tầm
    // (~300ms) để nuốt các lần SRF05 clone trả -1 xen giữa.
    static uint8_t nearCount = 0, farCount = 0, missCount = 0;
    if (cm >= PROX_MIN_CM && cm <= PROX_CM) {
      if (nearCount < 10) nearCount++;
      farCount = 0;
      missCount = 0;
    } else if (cm < 0) {
      if (missCount < 255) missCount++;
      nearCount = 0;
    } else {
      if (farCount < 10) farCount++;
      missCount = 0;
      nearCount = 0;
    }
    if (!proxAlarm && nearCount >= PROX_ON_COUNT) {
      proxAlarm = true;
      Serial.println(F("PROX! co nguoi lai gan"));
      if (warmedUp) link.println(F("NEAR"));
    } else if (proxAlarm && (farCount >= 5 || missCount >= PROX_MISS_LIMIT)) {
      proxAlarm = false;
      Serial.println(F("PROX het"));
    }

    bool nowInBeam = (cm >= DOOR_MIN_CM && cm <= DOOR_CM);
    if (nowInBeam && !inBeam && (long)(millis() - doorRefractUntil) >= 0) {
      link.println(F("DOOR"));
      Serial.println(F("TX DOOR"));
      doorRefractUntil = millis() + DOOR_REFRACT_MS;
    }
    inBeam = nowInBeam;
  }

#ifdef STANDALONE_DEMO
  // 4b) Demo 1 board: còi bíp tại chỗ. Chuyển động = nhanh (ưu tiên), khoảng cách = chậm. Hết thì tắt dứt.
  static unsigned long beepT = 0;
  static bool beepPhase = false;
  static bool wasAlarm = false;
  unsigned long period = motionAlarm ? MOTION_BEEP_MS : (proxAlarm ? BEEP_MS : 0);
  if (period) {
    if (millis() - beepT >= period) {
      beepT = millis();
      beepPhase = !beepPhase;
      setBuzzer(beepPhase);
    }
  } else if (wasAlarm) {  // vừa hết mọi báo động → tắt dứt (không đụng còi do nguồn khác)
    setBuzzer(false);
    beepPhase = false;
  }
  wasAlarm = (period != 0);
#else
  // 4b) Bản 3 board: còi chỉ theo lệnh BUZ từ Node (Node biết armed); BUZ:1 kêu thành nhịp hú.
  static unsigned long sirenT = 0;
  static bool sirenPhase = false;
  if (buzzerOn) {
    if (millis() - sirenT >= SIREN_BEEP_MS) {
      sirenT = millis();
      sirenPhase = !sirenPhase;
      digitalWrite(PIN_BUZZER, sirenPhase ? HIGH : LOW);
    }
  } else {
    sirenPhase = false;
  }
#endif

  // 4c) Trạng thái cảm biến + heartbeat cho Node
  static unsigned long lastStatus = 0;
  if (millis() - lastStatus >= STATUS_MS) {
    lastStatus = millis();
    link.print(F("S:"));
    link.print(pir ? 1 : 0);
    link.print(',');
    link.println(lastCm);
  }

  // 5) LCD dòng 2: trạng thái cảm biến cục bộ
  static unsigned long lastLcd = 0;
#ifndef STANDALONE_DEMO
  // Còi đóng cắt có thể làm LCD lệch nhịp 4-bit, rác giữ nguyên tới khi khởi tạo lại. begin() chặn ~60ms.
  static unsigned long lastResync = 0;
  static bool buzzerWas = false;
  if (buzzerOn != buzzerWas || millis() - lastResync >= (buzzerOn ? LCD_RESYNC_SIREN_MS : LCD_RESYNC_IDLE_MS)) {
    buzzerWas = buzzerOn;
    lastResync = millis();
    lcd.begin(16, 2);
    lcd.setCursor(0, 0);
    lcd.print(lcdLine1);
    lastLcd = millis() - 400;  // vẽ lại dòng 2 ngay
  }
#endif
  if (millis() - lastLcd >= 400) {
    lastLcd = millis();
    char buf[17];
    if (lastCm < 0)
      snprintf(buf, sizeof buf, "PIR:%d D:--cm %s ", pir, buzzerOn ? "B" : " ");
    else
      snprintf(buf, sizeof buf, "PIR:%d D:%3ldcm %s", pir, lastCm, buzzerOn ? "B" : " ");
    lcd.setCursor(0, 1);
    lcd.print(buf);
    // (bỏ in định kỳ qua USB — chỉ in khi PIR/PROX đổi trạng thái; LCD vẫn hiện liên tục)
  }
}

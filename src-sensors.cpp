// PIR (cạnh lên → MOTION) và reed cửa (debounce → DOOR_OPEN/CLOSE). Poll trong loop().
#include "app.h"
#include "board.h"
#include "config.h"

static bool pirLast = false;
static bool doorOpen = false;      // trạng thái đã xác nhận
static bool doorRaw = false;
static uint32_t doorChangedMs = 0;

static bool readDoorOpen() { return digitalRead(PIN_REED) == REED_OPEN_LEVEL; }

void sensorsInit() {
  pinMode(PIN_PIR, INPUT_PULLDOWN);
  pinMode(PIN_REED, INPUT_PULLUP);
  pirLast = digitalRead(PIN_PIR);
  doorOpen = doorRaw = readDoorOpen();  // trạng thái lúc khởi động không sinh sự kiện
}

bool doorIsOpen() { return doorOpen; }

void sensorsLoop() {
  bool pir = digitalRead(PIN_PIR);
  if (pir && !pirLast) handleEvent(EventType::MOTION);
  pirLast = pir;

  bool raw = readDoorOpen();
  uint32_t now = millis();
  if (raw != doorRaw) {
    doorRaw = raw;
    doorChangedMs = now;
  } else if (raw != doorOpen && now - doorChangedMs >= REED_DEBOUNCE_MS) {
    doorOpen = raw;
    handleEvent(doorOpen ? EventType::DOOR_OPEN : EventType::DOOR_CLOSE);
  }
}

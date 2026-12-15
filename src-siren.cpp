#include "app.h"
#include "board.h"
#include "config.h"

static SirenTimer timer;

static void drive(bool on) { digitalWrite(PIN_SIREN, on == SIREN_ACTIVE_HIGH ? HIGH : LOW); }

void sirenInit() {
  pinMode(PIN_SIREN, OUTPUT);
  drive(false);
}

void sirenOn() {
  timer.start(millis(), SIREN_DURATION_MS);
  drive(true);
}

void sirenOff() {
  timer.stop();
  drive(false);
}

bool sirenActive() { return timer.active(millis()); }

void sirenLoop() {
  static bool was = false;
  bool now = sirenActive();
  if (was && !now) drive(false);  // hết giờ → tắt
  was = now;
}

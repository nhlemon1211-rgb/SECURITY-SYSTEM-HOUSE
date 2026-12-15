// Chẩn đoán dây link: đảo 17 mỗi 1000ms, đọc 16 với pull-up và pull-down.
#include <Arduino.h>
void setup() { Serial.begin(115200); pinMode(17, OUTPUT); digitalWrite(17, LOW); }
void loop() {
  static uint32_t t = 0; static bool o = false;
  if (millis() - t >= 1000) { t = millis(); o = !o; digitalWrite(17, o); }
  pinMode(16, INPUT_PULLUP); delay(5); int pu = digitalRead(16);
  pinMode(16, INPUT_PULLDOWN); delay(5); int pd = digitalRead(16);
  Serial.printf("NODE t=%5lu OUT17=%d  IN16 pu=%d pd=%d %s\n", millis(), o, pu, pd, pu != pd ? "(HO)" : "");
  delay(240);
}

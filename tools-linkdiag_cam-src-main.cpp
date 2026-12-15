// Chẩn đoán dây link: đảo 12 mỗi 1500ms, đọc 13 với pull-up và pull-down.
#include <Arduino.h>
void setup() { Serial.begin(115200); pinMode(12, OUTPUT); digitalWrite(12, LOW); }
void loop() {
  static uint32_t t = 0; static bool o = false;
  if (millis() - t >= 1500) { t = millis(); o = !o; digitalWrite(12, o); }
  pinMode(13, INPUT_PULLUP); delay(5); int pu = digitalRead(13);
  pinMode(13, INPUT_PULLDOWN); delay(5); int pd = digitalRead(13);
  Serial.printf("CAM t=%5lu OUT12=%d  IN13 pu=%d pd=%d %s\n", millis(), o, pu, pd, pu != pd ? "(HO)" : "");
  delay(240);
}

// BEFORE: blocking version, kept only for comparison.
// LED toggles every 250 ms, a status line is sent every 1000 ms.

const uint8_t LED_PIN = LED_BUILTIN;
uint32_t toggles = 0;

void setup() {
  pinMode(LED_PIN, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  for (uint8_t i = 0; i < 4; i++) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    toggles++;
    delay(250);  // CPU can do nothing else here
  }
  // The time spent here and in the loop is added on top of the delays,
  // so the schedule slowly drifts.
  Serial.print(F("t="));
  Serial.print(millis());
  Serial.print(F(" toggles="));
  Serial.println(toggles);
}

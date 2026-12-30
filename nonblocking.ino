// AFTER: non-blocking version for Arduino Uno / Nano (ATmega328P, 16 MHz).
// Timer1 raises an interrupt every 1 ms. loop() runs two tasks off that tick:
//   1. toggle the LED every 250 ms
//   2. send a status line every 1000 ms

#include <util/atomic.h>

const uint8_t LED_PIN = LED_BUILTIN;
const uint32_t LED_PERIOD_MS = 250;
const uint32_t REPORT_PERIOD_MS = 1000;

volatile uint32_t tickMs = 0;  // written by the ISR only

uint32_t nextLed = LED_PERIOD_MS;
uint32_t nextReport = REPORT_PERIOD_MS;
uint32_t toggles = 0;

// Keep the ISR short: count the tick and leave.
ISR(TIMER1_COMPA_vect) {
  tickMs++;
}

void startTick() {
  noInterrupts();
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1 = 0;
  OCR1A = F_CPU / 64 / 1000 - 1;        // 249 at 16 MHz = 1 ms
  TIFR1 = _BV(OCF1A);                   // clear any stale flag
  TIMSK1 = _BV(OCIE1A);                 // enable compare-match interrupt
  TCCR1B = _BV(WGM12) | _BV(CS11) | _BV(CS10);  // CTC mode, prescaler 64
  interrupts();
}

// A 32-bit read takes several instructions on AVR, so block the ISR briefly.
uint32_t now() {
  uint32_t copy;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    copy = tickMs;
  }
  return copy;
}

// True once per period. Safe when the counter rolls over.
bool isDue(uint32_t t, uint32_t &next, uint32_t period) {
  if ((int32_t)(t - next) < 0) return false;
  next += period;  // from the schedule, not from t, so lateness never adds up
  return true;
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  Serial.begin(115200);
  startTick();
}

void loop() {
  uint32_t t = now();

  if (isDue(t, nextLed, LED_PERIOD_MS)) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    toggles++;
  }

  if (isDue(t, nextReport, REPORT_PERIOD_MS)) {
    // Print only if the line fits in the TX buffer, so print() cannot wait.
    if (Serial.availableForWrite() >= 40) {
      Serial.print(F("t="));
      Serial.print(t);
      Serial.print(F(" toggles="));
      Serial.println(toggles);
    }
  }
}

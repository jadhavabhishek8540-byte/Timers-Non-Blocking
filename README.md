# Timers and non-blocking code

Arduino Uno / Nano (ATmega328P, 16 MHz). No extra parts needed.

Two things run at different rates:

| Task | Period |
|---|---|
| Toggle the built-in LED (pin 13) | 250 ms |
| Send a status line over serial | 1000 ms |

- `blocking/` is the "before" version, using `delay()`
- `nonblocking/` is the rewrite, using a Timer1 interrupt

## How to run

1. Open `nonblocking/nonblocking.ino` in the Arduino IDE.
2. Select **Arduino Uno** (or Nano) and the port, then click **Upload**.
3. Open the Serial Monitor at **115200 baud**.

The LED blinks and a line such as `t=3000 toggles=12` appears every second.

## Why the change

`delay()` stops the program until the time is up, so nothing else in `loop()` can run.
Any other work, such as printing, is also added on top of the delay, so timing drifts.

## How it works

- **Timer1 in CTC mode** interrupts every 1 ms: 16 MHz / 64 / 250 = 1000 Hz (`OCR1A = 249`).
- **The ISR only increments a counter.** The real work happens in `loop()`.
- **The counter is read atomically**, because an 8-bit CPU could otherwise be interrupted halfway through reading 32 bits.
- **Each deadline advances by its period** (`next += period`), so a late run does not push back later ones.
- **Rollover is handled** by checking the signed difference `(int32_t)(t - next)`.
- **Serial cannot stall the loop:** a line is printed only if the transmit buffer has room, otherwise it is skipped.

## Decisions

- Timer1 rather than Timer0, which the Arduino core already uses for `millis()`.
  Taking over Timer1 means the Servo library and PWM on pins 9 and 10 cannot be used alongside this.
- A 1 ms tick is enough for periods in the hundreds of milliseconds.
- If `loop()` were ever blocked for longer than a period, the missed runs would execute back to back to catch up.

## Test results

60 seconds in the `simavr` simulator (not measured on a physical board):

| Version | Average LED interval | Behaviour over 60 s |
|---|---|---|
| Blocking | 250.14 ms | about 33 ms late, and growing |
| Non-blocking | 250.00 ms | no accumulated drift |

On real hardware, accuracy is also limited by the board's clock source.

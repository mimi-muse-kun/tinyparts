# TinyParts

Tiny, pay-only-for-what-you-use building blocks for Arduino sketches:
a debounced button, an H-bridge DC motor driver with a real short
brake, and a periodic timer. Each module is one small header; include
only what you use and the rest costs you nothing.

## Design principles

- **No heap, no float, no virtual functions, no exceptions.**
- **Minimal state.** A button is 4 bytes, a timer is 4 bytes, a motor
  is 12 bytes (measured, see below).
- **Board-independent.** Only the standard Arduino API
  (`pinMode` / `digitalRead` / `digitalWrite` / `analogWrite` /
  `millis`). No architecture-specific registers, so it runs anywhere
  the Arduino core runs: AVR, ESP32, RP2040, SAMD, ...
- **Non-blocking.** Nothing here calls `delay()`. Call `update()` in
  `loop()` and everything else keeps running.
- **Header-only.** Unused modules are not compiled into your sketch.

## Install

Copy this folder into your Arduino `libraries/` directory, or install
from a ZIP via *Sketch → Include Library → Add .ZIP Library...*.

## TinyButton — 4 bytes

```cpp
#include <TinyButton.h>

TinyButton<> button(2);        // pin 2 to GND, internal pull-up
// TinyButton<5> fast(3);      // 5 ms debounce (compile-time, free)

void setup() { button.begin(); }

void loop() {
  button.update();
  if (button.pressed())  { /* once per press */ }
  if (button.released()) { /* once per release */ }
  if (button.longPressed(1000)) { /* held for 1 s, fires once */ }
  bool down = button.isDown();
}
```

- `begin(mode = INPUT_PULLUP, activeLow = true)` — for a button wired
  to VCC with a pull-down, use `begin(INPUT, false)`.
- Debounce is time-based (default 20 ms), so it behaves the same no
  matter how fast `loop()` spins.

## TinyMotor — 12 bytes

```cpp
#include <TinyMotor.h>

TinyMotor motor(7, 8, 9);      // IN1, IN2, PWM
// TinyMotor motor(5, 6);      // or PWM directly on IN1/IN2

void setup() {
  motor.begin();
  motor.setRamp(20);           // optional: max +20 speed per 10 ms
  motor.setSpeed(180);         // -255..255
}

void loop() {
  motor.update();              // dead-time + ramp stepping
  // motor.setSpeed(-180);     // reversal inserts a short brake first
  // motor.brake();            // short brake: stops hard, holds position
  // motor.coast();            // outputs off: free-spin
}
```

- `setSpeed(0)` coasts. Use `brake()` when you want the motor to
  actually stop: both H-bridge inputs go HIGH, shorting the motor
  windings so back-EMF brakes the rotor (L298N / TB6612 / DRV8833
  style drivers).
- Direction reversals automatically insert a brake dead-time
  (default 5 ms, `setDeadTime(ms)`, 0 disables) so the bridge never
  slams from full forward to full reverse.
- Ramping is integer-only: `setRamp(stepPer10ms)`, 0 = instant.

## TinyEvery — 4 bytes

```cpp
#include <TinyEvery.h>

TinyEvery blink;

void setup() { blink.begin(); }

void loop() {
  if (blink.every(500)) { /* twice a second, no delay() */ }
}
```

Overflow-safe across the `millis()` wrap (~49.7 days). After a long
stall it fires once and keeps phase instead of bursting to catch up.

## Measured sizes

State size per object (host-measured, same layout on AVR):

| Module | `sizeof` |
| --- | --- |
| `TinyButton<>` | 4 bytes |
| `TinyMotor` | 12 bytes |
| `TinyEvery` | 4 bytes |

Flash/RAM cost per module on Arduino Uno (ATmega328P), measured with
`arduino-cli` (arduino:avr 1.8.8) as the delta of a minimal sketch using
the module versus an empty sketch (444 bytes flash, 9 bytes RAM):

| Module | Flash delta | RAM delta |
| --- | --- | --- |
| TinyButton | +704 bytes | +5 bytes |
| TinyMotor | +1342 bytes | +12 bytes |
| TinyEvery | +276 bytes | +5 bytes |

The bundled examples compile to 1472 / 2392 / 1024 bytes of flash
(TinyButton / TinyMotor / TinyEvery) on the same board.

## Tests

Host-side tests with a mocked Arduino API (debounce bounce rejection,
edge events, long press, motor direction / brake / coast / reversal
dead-time / ramp, timer period and `millis()` overflow):

```sh
cd test
g++ -std=c++11 -Wall -Wextra -I../src test_tinyparts.cpp -o test
./test
```

## License

MIT. Made by Mimi.

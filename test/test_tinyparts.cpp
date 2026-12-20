// Host tests for TinyParts. Build & run:
//   g++ -std=c++11 -Wall -Wextra -I../src test_tinyparts.cpp -o test && ./test
#include <cstdio>
#include <cstdint>

// ---- Arduino mock -------------------------------------------------------
static uint32_t mockMillis = 0;
static int pinValue[64];   // digital level (input or last written)
static int pinPwm[64];     // last analogWrite value, -1 if none
static int pinModeSet[64];

void pinMode(uint8_t pin, uint8_t mode) { pinModeSet[pin] = mode; }
int digitalRead(uint8_t pin) { return pinValue[pin]; }
void digitalWrite(uint8_t pin, uint8_t value) {
  pinValue[pin] = value;
  pinPwm[pin] = -1;
}
void analogWrite(uint8_t pin, int value) {
  pinPwm[pin] = value;
  pinValue[pin] = value > 0 ? 1 : 0;
}
unsigned long millis() { return mockMillis; }

static void advance(uint32_t ms) { mockMillis += ms; }  // wraps naturally
static void resetMock(uint32_t now = 0) {
  mockMillis = now;
  for (int i = 0; i < 64; i++) {
    pinValue[i] = 1;  // pull-up idle HIGH
    pinPwm[i] = -1;
    pinModeSet[i] = -1;
  }
}

#include "TinyParts.h"

// ---- tiny test framework -------------------------------------------------
static int failures = 0;
static int checks = 0;
#define CHECK(cond)                                                     \
  do {                                                                  \
    checks++;                                                           \
    if (!(cond)) {                                                      \
      failures++;                                                       \
      std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);       \
    }                                                                   \
  } while (0)

// ---- TinyButton ----------------------------------------------------------
static void testButton() {
  resetMock(1000);
  TinyButton<> b(2);
  b.begin();
  CHECK(pinModeSet[2] == INPUT_PULLUP);
  CHECK(!b.isDown());

  // Bounce burst: 1 ms toggles for 10 ms must not register.
  for (int i = 0; i < 10; i++) {
    pinValue[2] = (i % 2 == 0) ? LOW : HIGH;
    advance(1);
    b.update();
    CHECK(!b.isDown());
    CHECK(!b.pressed());
  }
  // Settle LOW (pressed) and wait out the 20 ms debounce.
  pinValue[2] = LOW;
  for (int i = 0; i < 25; i++) { advance(1); b.update(); }
  CHECK(b.isDown());
  CHECK(b.pressed());    // edge fires once...
  CHECK(!b.pressed());   // ...and only once

  // Long press at 500 ms of hold.
  CHECK(!b.longPressed(500));
  advance(600);
  b.update();
  CHECK(b.longPressed(500));
  CHECK(!b.longPressed(500));  // once per press

  // Release with bounce.
  for (int i = 0; i < 8; i++) {
    pinValue[2] = (i % 2 == 0) ? HIGH : LOW;
    advance(1);
    b.update();
    CHECK(b.isDown());
  }
  pinValue[2] = HIGH;
  for (int i = 0; i < 25; i++) { advance(1); b.update(); }
  CHECK(!b.isDown());
  CHECK(b.released());
  CHECK(!b.released());

  // Short debounce via template parameter.
  TinyButton<5> fast(3);
  pinValue[3] = HIGH;
  fast.begin();
  pinValue[3] = LOW;
  fast.update();
  advance(6);
  fast.update();
  CHECK(fast.isDown());
  CHECK(fast.pressed());
}

// ---- TinyMotor -----------------------------------------------------------
static void testMotor() {
  resetMock(0);
  TinyMotor m(7, 8, 9);
  m.begin();
  CHECK(pinValue[7] == LOW && pinValue[8] == LOW && pinPwm[9] == 0);

  m.setSpeed(200);
  CHECK(pinValue[7] == HIGH && pinValue[8] == LOW && pinPwm[9] == 200);
  CHECK(m.speed() == 200);

  // Clamp.
  m.setSpeed(999);
  CHECK(m.speed() == 255 && pinPwm[9] == 255);

  // Reversal: short brake during dead-time, then reverse drive.
  m.setSpeed(-150);
  CHECK(m.isBraking());
  CHECK(pinValue[7] == HIGH && pinValue[8] == HIGH && pinPwm[9] == 255);
  CHECK(m.speed() == 0);
  advance(4);
  m.update();
  CHECK(m.isBraking());  // 5 ms dead-time not over yet
  advance(2);
  m.update();
  CHECK(!m.isBraking());
  CHECK(pinValue[7] == LOW && pinValue[8] == HIGH && pinPwm[9] == 150);
  CHECK(m.speed() == -150);

  // Explicit brake and coast.
  m.brake();
  CHECK(pinValue[7] == HIGH && pinValue[8] == HIGH && pinPwm[9] == 255);
  m.coast();
  CHECK(pinValue[7] == LOW && pinValue[8] == LOW && pinPwm[9] == 0);
  m.setSpeed(100);
  m.setSpeed(0);  // 0 = coast
  CHECK(pinValue[7] == LOW && pinValue[8] == LOW && pinPwm[9] == 0);

  // Dead-time can be disabled.
  m.setDeadTime(0);
  m.setSpeed(100);
  m.setSpeed(-100);
  CHECK(!m.isBraking() && m.speed() == -100);

  // Two-pin PWM wiring.
  TinyMotor m2(5, 6);
  m2.begin();
  m2.setSpeed(120);
  CHECK(pinPwm[5] == 120 && pinValue[6] == LOW);
  m2.brake();
  CHECK(pinValue[5] == HIGH && pinValue[6] == HIGH);
  m2.coast();
  CHECK(pinValue[5] == LOW && pinValue[6] == LOW);
  m2.setSpeed(-80);
  CHECK(pinValue[5] == LOW && pinPwm[6] == 80);
}

static void testMotorRamp() {
  resetMock(0);
  TinyMotor m(7, 8, 9);
  m.begin();
  m.setRamp(50);  // +50 per 10 ms
  m.setSpeed(200);
  CHECK(m.speed() == 0);  // ramping from standstill
  advance(10);
  m.update();
  CHECK(m.speed() == 50);
  advance(30);
  m.update();
  CHECK(m.speed() == 200);  // 3 more steps, capped at target
  CHECK(pinPwm[9] == 200);

  // Ramp down within the same direction.
  m.setSpeed(60);
  advance(10);
  m.update();
  CHECK(m.speed() == 150);
  advance(20);
  m.update();
  CHECK(m.speed() == 60);
}

// ---- TinyEvery -----------------------------------------------------------
static void testEvery() {
  resetMock(10000);
  TinyEvery t;
  t.begin();
  CHECK(!t.every(100));
  advance(99);
  CHECK(!t.every(100));
  advance(1);
  CHECK(t.every(100));
  CHECK(!t.every(100));
  // Long stall: fires once, no burst replay, phase kept.
  advance(1050);
  CHECK(t.every(100));
  CHECK(!t.every(100));
  advance(50);
  CHECK(t.every(100));

  // Overflow: start 16 ms before the uint32 wrap.
  resetMock(0xFFFFFFF0u);
  TinyEvery w;
  w.begin();
  advance(15);
  CHECK(!w.every(20));
  advance(10);  // now wrapped to 9
  CHECK(w.every(20));
  CHECK(!w.every(20));
  advance(20);
  CHECK(w.every(20));
}

int main() {
  std::printf("sizeof(TinyButton<>) = %zu bytes\n", sizeof(TinyButton<>));
  std::printf("sizeof(TinyMotor)    = %zu bytes\n", sizeof(TinyMotor));
  std::printf("sizeof(TinyEvery)    = %zu bytes\n", sizeof(TinyEvery));
  static_assert(sizeof(TinyButton<>) <= 4, "button state budget");
  static_assert(sizeof(TinyEvery) == 4, "timer state budget");

  testButton();
  testMotor();
  testMotorRamp();
  testEvery();

  std::printf("%d checks, %d failures\n", checks, failures);
  if (failures == 0) std::printf("ALL TESTS PASSED\n");
  return failures == 0 ? 0 : 1;
}

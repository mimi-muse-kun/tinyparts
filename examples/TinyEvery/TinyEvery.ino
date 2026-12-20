// Blink without delay(), the 4-byte way.
#include <TinyEvery.h>

TinyEvery blink;
bool on = false;

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  blink.begin();
}

void loop() {
  if (blink.every(500)) {
    on = !on;
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
  }
  // loop() stays free for buttons, motors, sensors...
}

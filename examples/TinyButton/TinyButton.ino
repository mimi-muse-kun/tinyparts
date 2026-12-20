// Button between pin 2 and GND (internal pull-up, no resistor needed).
#include <TinyButton.h>

TinyButton<> button(2);  // 20 ms debounce, 4 bytes of state

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  button.begin();
}

void loop() {
  button.update();
  if (button.pressed()) digitalWrite(LED_BUILTIN, HIGH);
  if (button.released()) digitalWrite(LED_BUILTIN, LOW);
  if (button.longPressed(1000)) {
    // Held for a full second: blink once.
    digitalWrite(LED_BUILTIN, LOW);
    delay(100);
    digitalWrite(LED_BUILTIN, HIGH);
  }
}

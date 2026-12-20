// H-bridge: IN1=7, IN2=8, PWM=9. Button on pin 2 toggles direction,
// button on pin 3 brakes. Reversals get a short brake automatically.
#include <TinyMotor.h>
#include <TinyButton.h>

TinyMotor motor(7, 8, 9);
TinyButton<> dirButton(2);
TinyButton<> brakeButton(3);
bool forward = true;

void setup() {
  motor.begin();
  motor.setRamp(20);  // gentle acceleration: +20 speed per 10 ms
  dirButton.begin();
  brakeButton.begin();
  motor.setSpeed(180);
}

void loop() {
  dirButton.update();
  brakeButton.update();
  motor.update();  // dead-time + ramp stepping

  if (dirButton.pressed()) {
    forward = !forward;
    motor.setSpeed(forward ? 180 : -180);
  }
  if (brakeButton.pressed()) motor.brake();   // short brake: stops hard
  if (brakeButton.released()) motor.coast();  // free-spin
}

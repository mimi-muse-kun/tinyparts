// TinyMotor - H-bridge DC motor control with short-brake, coast,
// reversal dead-time and optional integer ramping.
// Part of TinyParts. MIT License.
#ifndef TINY_MOTOR_H
#define TINY_MOTOR_H

#include <stdint.h>
#ifdef ARDUINO
#include <Arduino.h>
#else
#ifndef INPUT
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define LOW 0
#define HIGH 1
#endif
void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t value);
void analogWrite(uint8_t pin, int value);
unsigned long millis();
#endif

// Two wiring styles:
//   TinyMotor m(in1, in2, pwm);  // direction pins + separate PWM pin
//   TinyMotor m(in1, in2);       // PWM directly on the direction pins
// Brake = both inputs HIGH (short brake on L298N/TB6612/DRV8833 style
// drivers). Coast = both inputs LOW (outputs high-impedance).
class TinyMotor {
 public:
  static const uint8_t kNoPwmPin = 255;

  TinyMotor(uint8_t in1, uint8_t in2, uint8_t pwmPin = kNoPwmPin)
      : _in1(in1), _in2(in2), _pwm(pwmPin), _flags(0),
        _current(0), _target(0), _stamp(0), _deadMs(5), _ramp(0) {}

  void begin() {
    pinMode(_in1, OUTPUT);
    pinMode(_in2, OUTPUT);
    if (_pwm != kNoPwmPin) pinMode(_pwm, OUTPUT);
    coast();
  }

  // Milliseconds of brake inserted before reversing direction.
  // 0 disables. Default 5.
  void setDeadTime(uint8_t ms) { _deadMs = ms; }

  // Max speed change per 10 ms (integer ramp). 0 = instant. Default 0.
  void setRamp(uint8_t stepPer10ms) { _ramp = stepPer10ms; }

  // -255..255. 0 coasts; call brake() for an active short brake.
  void setSpeed(int16_t speed) {
    if (speed > 255) speed = 255;
    if (speed < -255) speed = -255;
    if (speed == 0) { coast(); return; }
    _target = speed;
    const bool reversing =
        _current != 0 && ((speed < 0) != (_current < 0));
    if (reversing && _deadMs > 0 && !(_flags & kPending)) {
      // Insert a short brake before driving the other way.
      _flags |= kPending;
      _current = 0;
      _stamp = now16();
      applyBrake();
      return;
    }
    if (!(_flags & kPending)) {
      if (_ramp == 0) _current = _target;
      _stamp = now16();
      applyDrive();
    }
    // If pending, update() applies the (possibly updated) target
    // once the dead-time has elapsed.
  }

  void brake() {
    _flags &= (uint8_t)~kPending;
    _current = 0;
    _target = 0;
    applyBrake();
  }

  void coast() {
    _flags &= (uint8_t)~kPending;
    _current = 0;
    _target = 0;
    applyCoast();
  }

  // Call every loop(): finishes dead-time and steps the ramp.
  void update() {
    const uint16_t now = now16();
    if (_flags & kPending) {
      if ((uint16_t)(now - _stamp) >= _deadMs) {
        _flags &= (uint8_t)~kPending;
        _stamp = now;
        if (_ramp == 0) _current = _target;
        applyDrive();
      }
      return;
    }
    if (_ramp != 0 && _current != _target) {
      const uint16_t elapsed = (uint16_t)(now - _stamp);
      if (elapsed >= 10) {
        _stamp = now;
        int16_t step = (int16_t)((elapsed / 10) * _ramp);
        if (_target > _current) {
          _current = (int16_t)(_current + step);
          if (_current > _target) _current = _target;
        } else {
          _current = (int16_t)(_current - step);
          if (_current < _target) _current = _target;
        }
        applyDrive();
      }
    }
  }

  int16_t speed() const { return _current; }
  int16_t targetSpeed() const { return _target; }
  bool isBraking() const { return _flags & kBraking; }

 private:
  enum : uint8_t { kPending = 1 << 0, kBraking = 1 << 1 };

  static uint16_t now16() { return (uint16_t)millis(); }

  void applyDrive() {
    _flags &= (uint8_t)~kBraking;
    const uint8_t duty =
        (uint8_t)(_current < 0 ? -_current : _current);
    if (_pwm != kNoPwmPin) {
      digitalWrite(_in1, _current > 0 ? HIGH : LOW);
      digitalWrite(_in2, _current < 0 ? HIGH : LOW);
      analogWrite(_pwm, duty);
    } else if (_current > 0) {
      analogWrite(_in1, duty);
      digitalWrite(_in2, LOW);
    } else if (_current < 0) {
      digitalWrite(_in1, LOW);
      analogWrite(_in2, duty);
    } else {
      digitalWrite(_in1, LOW);
      digitalWrite(_in2, LOW);
    }
  }

  void applyBrake() {
    _flags |= kBraking;
    digitalWrite(_in1, HIGH);
    digitalWrite(_in2, HIGH);
    if (_pwm != kNoPwmPin) analogWrite(_pwm, 255);
  }

  void applyCoast() {
    _flags &= (uint8_t)~kBraking;
    digitalWrite(_in1, LOW);
    digitalWrite(_in2, LOW);
    if (_pwm != kNoPwmPin) analogWrite(_pwm, 0);
  }

  uint8_t _in1, _in2, _pwm, _flags;
  int16_t _current, _target;
  uint16_t _stamp;
  uint8_t _deadMs, _ramp;
};

#endif  // TINY_MOTOR_H

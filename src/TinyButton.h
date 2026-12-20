// TinyButton - debounced button input in 4 bytes of state.
// Part of TinyParts. MIT License.
#ifndef TINY_BUTTON_H
#define TINY_BUTTON_H

#include <stdint.h>
#ifdef ARDUINO
#include <Arduino.h>
#else
// Host-test declarations (provided by the test harness).
#ifndef INPUT
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define LOW 0
#define HIGH 1
#endif
void pinMode(uint8_t pin, uint8_t mode);
int digitalRead(uint8_t pin);
unsigned long millis();
#endif

// DebounceMs is a compile-time constant so it costs no RAM.
// Default wiring: button between pin and GND, internal pull-up on.
template <uint8_t DebounceMs = 20>
class TinyButtonT {
 public:
  explicit TinyButtonT(uint8_t pin)
      : _pin(pin), _flags(0), _since(0) {}

  // mode: INPUT_PULLUP (default) or INPUT. activeLow: true when a
  // pressed button reads LOW (the usual pull-up wiring).
  void begin(uint8_t mode = INPUT_PULLUP, bool activeLow = true) {
    pinMode(_pin, mode);
    _flags = activeLow ? kActiveLow : 0;
    if (readRaw()) _flags |= kStable | kCandidate;
    _since = now16();
  }

  // Call every loop(). Never blocks.
  void update() {
    const bool raw = readRaw();
    const uint16_t now = now16();
    if (raw != candidate()) {
      setFlag(kCandidate, raw);
      _since = now;
      if (DebounceMs == 0) confirm(now);
    } else if (candidate() != stable() &&
               (uint16_t)(now - _since) >= DebounceMs) {
      confirm(now);
    }
  }

  bool isDown() const { return stable(); }

  // Edge events: each returns true exactly once per transition.
  bool pressed() { return takeFlag(kPressed); }
  bool released() { return takeFlag(kReleased); }

  // True once when the button has been held for at least ms.
  // Call every loop() while interested.
  bool longPressed(uint16_t ms) {
    if (stable() && !(_flags & kLongFired) &&
        (uint16_t)(now16() - _since) >= ms) {
      _flags |= kLongFired;
      return true;
    }
    return false;
  }

 private:
  enum : uint8_t {
    kStable = 1 << 0,
    kCandidate = 1 << 1,
    kPressed = 1 << 2,
    kReleased = 1 << 3,
    kLongFired = 1 << 4,
    kActiveLow = 1 << 5
  };

  static uint16_t now16() { return (uint16_t)millis(); }
  bool readRaw() const {
    const int v = digitalRead(_pin);
    return (_flags & kActiveLow) ? (v == LOW) : (v == HIGH);
  }
  bool stable() const { return _flags & kStable; }
  bool candidate() const { return _flags & kCandidate; }
  void setFlag(uint8_t bit, bool on) {
    if (on) _flags |= bit; else _flags &= (uint8_t)~bit;
  }
  bool takeFlag(uint8_t bit) {
    if (_flags & bit) { _flags &= (uint8_t)~bit; return true; }
    return false;
  }
  void confirm(uint16_t now) {
    setFlag(kStable, candidate());
    _since = now;
    if (stable()) {
      _flags |= kPressed;
      _flags &= (uint8_t)~kLongFired;
    } else {
      _flags |= kReleased;
    }
  }

  uint8_t _pin;
  uint8_t _flags;
  uint16_t _since;  // when the candidate last changed / was confirmed
};

template <uint8_t DebounceMs = 20>
using TinyButton = TinyButtonT<DebounceMs>;

#endif  // TINY_BUTTON_H

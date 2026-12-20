// TinyEvery - non-blocking periodic timer in 4 bytes of state.
// Part of TinyParts. MIT License.
#ifndef TINY_EVERY_H
#define TINY_EVERY_H

#include <stdint.h>
#ifdef ARDUINO
#include <Arduino.h>
#else
unsigned long millis();
#endif

class TinyEvery {
 public:
  TinyEvery() : _last(0) {}

  // Start counting from now. Without begin(), the first every()
  // fires as soon as `ms` has elapsed since boot.
  void begin() { _last = (uint32_t)millis(); }
  void reset() { begin(); }

  // True once per period. Overflow-safe across the millis() wrap.
  // Keeps phase without bursting after a long stall: missed periods
  // are skipped, not replayed.
  bool every(uint32_t ms) {
    if (ms == 0) return true;
    const uint32_t now = (uint32_t)millis();
    const uint32_t elapsed = now - _last;  // unsigned: wrap-safe
    if (elapsed < ms) return false;
    _last = now - (elapsed % ms);
    return true;
  }

  uint32_t elapsed() const { return (uint32_t)millis() - _last; }

 private:
  uint32_t _last;
};

#endif  // TINY_EVERY_H

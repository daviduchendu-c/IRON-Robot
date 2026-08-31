#pragma once

#include <Arduino.h>

namespace EyeLights {
  void begin();
  void setColor(uint8_t r, uint8_t g, uint8_t b);
  void setWhite(uint8_t brightness);

  // A voice session paints the eyes for its whole duration (listening / thinking /
  // speaking, docs/Iron.md Section 2 "Expressions"). While locked, the mode animations'
  // setColor/setWhite calls are ignored instead of fighting the session for the LEDs;
  // the lock holder writes through the *Locked variants. lock() does not change the
  // current color, so the caller can save and restore it around the session.
  void lock();
  void unlock();
  bool isLocked();
  void setColorLocked(uint8_t r, uint8_t g, uint8_t b);
  void setWhiteLocked(uint8_t brightness);
}

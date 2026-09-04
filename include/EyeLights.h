#pragma once

#include <Arduino.h>

namespace EyeLights {
  void begin();
  void setColor(uint8_t r, uint8_t g, uint8_t b);

  // A voice session paints the eyes for its whole duration (listening / thinking /
  // speaking, docs/Iron.md Section 2 "Expressions"). While locked, the mode animations'
  // setColor calls are ignored instead of fighting the session for the LEDs; the lock
  // holder writes through the *Locked variant. lock() does not change the current
  // color, so the caller can save and restore it around the session.
  void lock();
  void unlock();
  bool isLocked();
  void setColorLocked(uint8_t r, uint8_t g, uint8_t b);

  // Global on/off switch, independent of mode. While disabled, every setColor /
  // setColorLocked call still records the requested color in robotState but writes
  // black to the physical LEDs, so whichever mode (Manual, Autonomous, Static, or a
  // voice session) is driving the eyes at the time stays dark until re-enabled, at
  // which point its last-requested color reappears immediately.
  void setEnabled(bool enabled);
  bool isEnabled();
}

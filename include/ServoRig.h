#pragma once

#include <Arduino.h>

namespace ServoRig {
  void begin();
  // Runs the hatch auto-close timer armed by openHatchTimed(). Call every loop().
  void tick();
  void setPan(int deg);
  void setTilt(int deg);
  // Moves the hatch now and cancels any pending auto-close.
  void setHatch(bool open);
  // Opens the hatch and closes it again after autoCloseMs. Used by the voice
  // "open the hatch" intent and the web UI's voice-command test button - the timer
  // lives here so there is one closer regardless of who opened it.
  void openHatchTimed(unsigned long autoCloseMs);
  void centerAll();
}

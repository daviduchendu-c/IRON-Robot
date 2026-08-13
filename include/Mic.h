#pragma once

#include <Arduino.h>

// Captures raw audio from the INMP441 mic (I2S0, docs/Iron.md Section 7.1) for the
// Implementation.md Stage 8 record/playback bench test. Not the Stage 10 wake-word
// capture path, which will read the same I2S peripheral once it exists.
namespace Mic {
  void begin();
  // Records durationMs of mono 16-bit audio and immediately plays it back through
  // Speaker - confirms both I2S peripherals work concurrently without bus conflicts.
  void loopbackTest(uint16_t durationMs);
}

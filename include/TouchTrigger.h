#pragma once

// TTP223 capacitive pad on GPIO40 (docs/Iron.md Section 4, Implementation.md Stage 9).
// A touch starts a voice session - the activation path that exists today, ahead of the
// Stage 10 offline wake word ("Iron"), which needs a trained TFLite model on the device.
namespace TouchTrigger {
  void begin();
  void tick();
}

#pragma once

namespace AutonomousDrive {
  void begin();
  void tick();
  // Hook for the future cloud voice pipeline (Implementation.md Stage 11); also
  // exposed as a manual "voice test" button in the web UI until that pipeline exists.
  void triggerVoiceHatch();
}

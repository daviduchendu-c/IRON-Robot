#pragma once

namespace AutonomousDrive {
  void begin();
  // Freezes maneuver timers as well as the motors. This lets voice recording pause
  // an avoidance maneuver without silently consuming its reverse/pivot duration.
  void setPaused(bool paused);
  void tick();
}

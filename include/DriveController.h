#pragma once

namespace Drive {
  void begin();
  // -255..255 per side; front+rear motors on a side always move together (skid-steer)
  void setSides(int leftSpeed, int rightSpeed);
  // x: -1..1 turn, y: -1..1 throttle (forward positive) - arcade mixing
  void setArcade(float x, float y);
  void stop();
}

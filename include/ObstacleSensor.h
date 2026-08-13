#pragma once

namespace ObstacleSensor {
  void begin();
  int readDistanceMm(); // -1 if out of range/invalid
}

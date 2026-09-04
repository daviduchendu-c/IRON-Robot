#pragma once

#include <Arduino.h>

namespace ServoRig {
  void begin();
  void setPan(int deg);
  void setTilt(int deg);
  void centerAll();
}

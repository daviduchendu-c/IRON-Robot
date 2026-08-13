#pragma once

namespace ServoRig {
  void begin();
  void setPan(int deg);
  void setTilt(int deg);
  void setHatch(bool open);
  void centerAll();
}

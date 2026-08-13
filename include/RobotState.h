#pragma once

#include <Arduino.h>

enum class RobotMode : uint8_t { MANUAL, AUTONOMOUS, STATIC_SHOW };

struct RobotState {
  RobotMode mode = RobotMode::MANUAL;
  bool hatchOpen = false;
  int panDeg = 90;
  int tiltDeg = 90;
  uint8_t eyeR = 0, eyeG = 120, eyeB = 255, eyeW = 0;
  int lastDistanceMm = -1;
};

extern RobotState robotState;

const char* modeToString(RobotMode m);
RobotMode modeFromString(const String& s);

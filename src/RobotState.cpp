#include "RobotState.h"

RobotState robotState;

const char* modeToString(RobotMode m) {
  switch (m) {
    case RobotMode::MANUAL: return "manual";
    case RobotMode::AUTONOMOUS: return "autonomous";
    case RobotMode::STATIC_SHOW: return "static";
  }
  return "manual";
}

RobotMode modeFromString(const String& s) {
  if (s == "autonomous") return RobotMode::AUTONOMOUS;
  if (s == "static") return RobotMode::STATIC_SHOW;
  return RobotMode::MANUAL;
}

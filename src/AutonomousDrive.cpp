#include "AutonomousDrive.h"

#include <Arduino.h>

#include "Config.h"
#include "DriveController.h"
#include "EyeLights.h"
#include "ObstacleSensor.h"
#include "RobotState.h"
#include "ServoRig.h"

namespace {
  enum class State { DRIVING, REVERSING, PIVOTING };
  State state = State::DRIVING;
  unsigned long stateStartMs = 0;
  bool pivotRight = true;

  unsigned long hatchOpenedAtMs = 0;
  bool hatchAutoCloseArmed = false;

  void enter(State s) {
    state = s;
    stateStartMs = millis();
  }
}

namespace AutonomousDrive {
  void begin() {
    enter(State::DRIVING);
    EyeLights::setColor(0, 200, 255);
  }

  void tick() {
    int distance = ObstacleSensor::readDistanceMm();
    robotState.lastDistanceMm = distance;
    unsigned long elapsed = millis() - stateStartMs;

    switch (state) {
      case State::DRIVING:
        if (distance > 0 && distance < Config::OBSTACLE_THRESHOLD_MM) {
          Drive::stop();
          EyeLights::setColor(255, 60, 0);
          enter(State::REVERSING);
        } else {
          Drive::setSides(Config::AUTO_DRIVE_SPEED, Config::AUTO_DRIVE_SPEED);
        }
        break;

      case State::REVERSING:
        Drive::setSides(-Config::AUTO_DRIVE_SPEED, -Config::AUTO_DRIVE_SPEED);
        if (elapsed >= Config::AVOID_REVERSE_MS) {
          pivotRight = !pivotRight;
          enter(State::PIVOTING);
        }
        break;

      case State::PIVOTING:
        if (pivotRight) Drive::setSides(Config::AUTO_TURN_SPEED, -Config::AUTO_TURN_SPEED);
        else Drive::setSides(-Config::AUTO_TURN_SPEED, Config::AUTO_TURN_SPEED);
        if (elapsed >= Config::AVOID_PIVOT_MS) {
          EyeLights::setColor(0, 200, 255);
          enter(State::DRIVING);
        }
        break;
    }

    if (hatchAutoCloseArmed && millis() - hatchOpenedAtMs >= Config::HATCH_AUTO_CLOSE_MS) {
      ServoRig::setHatch(false);
      hatchAutoCloseArmed = false;
    }
  }

  void triggerVoiceHatch() {
    ServoRig::setHatch(true);
    hatchOpenedAtMs = millis();
    hatchAutoCloseArmed = true;
  }
}

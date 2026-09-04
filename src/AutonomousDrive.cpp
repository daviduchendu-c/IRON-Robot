#include "AutonomousDrive.h"

#include <Arduino.h>

#include "Config.h"
#include "DriveController.h"
#include "EyeLights.h"
#include "ObstacleSensor.h"
#include "RobotState.h"

namespace {
  enum class State { DRIVING, SETTLING, REVERSING, PIVOTING };
  State state = State::DRIVING;
  unsigned long stateStartMs = 0;
  unsigned long lastSampleMs = 0;
  unsigned long pausedAtMs = 0;
  bool pivotRight = true;
  bool isPaused = false;
  uint8_t closeReadings = 0;
  int distanceMm = -1;

  void enter(State s) {
    state = s;
    stateStartMs = millis();
  }
}

namespace AutonomousDrive {
  void begin() {
    enter(State::DRIVING);
    lastSampleMs = 0;
    pausedAtMs = 0;
    isPaused = false;
    closeReadings = 0;
    distanceMm = -1;
    EyeLights::setColor(0, 200, 255);
  }

  void setPaused(bool paused) {
    if (paused == isPaused) return;
    isPaused = paused;
    if (paused) {
      pausedAtMs = millis();
      Drive::stop();
    } else {
      // Preserve the amount of maneuver time still owed when the pause began.
      stateStartMs += millis() - pausedAtMs;
      lastSampleMs = 0; // take a fresh reading before moving again
    }
  }

  void tick() {
    if (isPaused) return;

    const unsigned long now = millis();
    bool freshReading = false;
    if (lastSampleMs == 0 || now - lastSampleMs >= Config::OBSTACLE_SAMPLE_MS) {
      distanceMm = ObstacleSensor::readDistanceMm();
      robotState.lastDistanceMm = distanceMm;
      lastSampleMs = now;
      freshReading = true;
    }
    unsigned long elapsed = millis() - stateStartMs;

    switch (state) {
      case State::DRIVING:
        if (freshReading) {
          if (distanceMm > 0 && distanceMm < Config::OBSTACLE_THRESHOLD_MM) {
            if (closeReadings < Config::OBSTACLE_CONFIRM_READINGS) ++closeReadings;
          } else {
            closeReadings = 0;
          }
        }
        if (closeReadings >= Config::OBSTACLE_CONFIRM_READINGS) {
          Drive::stop();
          EyeLights::setColor(255, 60, 0);
          closeReadings = 0;
          enter(State::SETTLING);
        } else {
          Drive::setSides(Config::AUTO_DRIVE_SPEED, Config::AUTO_DRIVE_SPEED);
        }
        break;

      case State::SETTLING:
        Drive::stop();
        if (elapsed >= Config::AVOID_SETTLE_MS) enter(State::REVERSING);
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
  }
}

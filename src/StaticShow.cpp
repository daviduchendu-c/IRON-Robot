#include "StaticShow.h"

#include <Arduino.h>

#include "Config.h"
#include "DriveController.h"
#include "EyeLights.h"
#include "ServoRig.h"
#include "Speaker.h"

namespace {
  // Mood palette (docs/Iron.md Section 2 "Expressions" placeholder, Section 9.3):
  // a head pose paired with a target eye color. The RGB channels continuously
  // crossfade into the *next* pose's color for the whole hold, rather than
  // snapping between them, so the color animation reads as one smooth cycle.
  struct Pose { int pan, tilt; uint8_t r, g, b; unsigned long holdMs; };

  const Pose POSES[] = {
    {90, 90,   0, 120, 255, 3000},
    {60, 100, 80,  40, 255, 2600},
    {120, 80,  0, 200, 120, 2600},
    {90, 130, 255, 140,  0, 2200},
  };
  constexpr int POSE_COUNT = sizeof(POSES) / sizeof(POSES[0]);

  int poseIndex = 0;
  unsigned long poseStartMs = 0;

  uint8_t lerpChannel(uint8_t from, uint8_t to, float t) {
    return (uint8_t)(from + (to - from) * t);
  }

  uint8_t currentR = 0, currentG = 0, currentB = 0;

  void applyPoseColor(float t) {
    const Pose& from = POSES[poseIndex];
    const Pose& to = POSES[(poseIndex + 1) % POSE_COUNT];
    currentR = lerpChannel(from.r, to.r, t);
    currentG = lerpChannel(from.g, to.g, t);
    currentB = lerpChannel(from.b, to.b, t);
    EyeLights::setColor(currentR, currentG, currentB);
  }

  // Blink: independent of the color crossfade above, dims the current mood
  // color toward black and back through a rise/hold/fall envelope on a
  // randomized cadence, and fires a soft speaker chirp on every Nth blink.
  // Arduino.h #defines RISING/FALLING for interrupt modes, so these use different names.
  enum class BlinkPhase { WAITING, RISE, HOLD, FALL };
  BlinkPhase blinkPhase = BlinkPhase::WAITING;
  unsigned long blinkPhaseStartMs = 0;
  unsigned long blinkWaitMs = 0;
  int blinkCount = 0;

  void enterBlinkPhase(BlinkPhase phase) {
    blinkPhase = phase;
    blinkPhaseStartMs = millis();
  }

  void scheduleNextBlink() {
    blinkWaitMs = random(Config::BLINK_INTERVAL_MIN_MS, Config::BLINK_INTERVAL_MAX_MS);
    enterBlinkPhase(BlinkPhase::WAITING);
  }

  void setBlinkLevel(float brightness) {
    EyeLights::setColor((uint8_t)(currentR * brightness), (uint8_t)(currentG * brightness), (uint8_t)(currentB * brightness));
  }

  void tickBlink() {
    unsigned long elapsed = millis() - blinkPhaseStartMs;
    switch (blinkPhase) {
      case BlinkPhase::WAITING:
        if (elapsed >= blinkWaitMs) enterBlinkPhase(BlinkPhase::RISE);
        break;

      case BlinkPhase::RISE: {
        float t = min(1.0f, (float)elapsed / Config::BLINK_RISE_MS);
        setBlinkLevel(1.0f - t);
        if (t >= 1.0f) enterBlinkPhase(BlinkPhase::HOLD);
        break;
      }

      case BlinkPhase::HOLD:
        if (elapsed >= Config::BLINK_HOLD_MS) {
          blinkCount++;
          if (blinkCount % Config::BLINK_CHIRPS_EVERY == 0) {
            Speaker::chirp(Config::CHIRP_FREQ_HZ, Config::CHIRP_DURATION_MS, Config::CHIRP_VOLUME);
          }
          enterBlinkPhase(BlinkPhase::FALL);
        }
        break;

      case BlinkPhase::FALL: {
        float t = min(1.0f, (float)elapsed / Config::BLINK_FALL_MS);
        setBlinkLevel(t);
        if (t >= 1.0f) scheduleNextBlink();
        break;
      }
    }
  }
}

namespace StaticShow {
  void begin() {
    Drive::stop();
    poseIndex = 0;
    poseStartMs = millis();
    ServoRig::setPan(POSES[poseIndex].pan);
    ServoRig::setTilt(POSES[poseIndex].tilt);
    applyPoseColor(0.0f);
    blinkCount = 0;
    scheduleNextBlink();
  }

  void tick() {
    unsigned long elapsed = millis() - poseStartMs;
    const Pose& current = POSES[poseIndex];
    applyPoseColor(min(1.0f, (float)elapsed / current.holdMs));
    if (elapsed >= current.holdMs) {
      poseIndex = (poseIndex + 1) % POSE_COUNT;
      poseStartMs = millis();
      ServoRig::setPan(POSES[poseIndex].pan);
      ServoRig::setTilt(POSES[poseIndex].tilt);
    }
    tickBlink();
  }
}

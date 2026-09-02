#include "EyeLights.h"

#include "Pins.h"
#include "RobotState.h"

namespace {
  // Channels 0-3 are used by DriveController.cpp - ESP32-S3's LEDC peripheral
  // only has 8 total, so motors and eye LEDs must share the same budget.
  constexpr int CH_R = 4, CH_G = 5, CH_B = 6;
  constexpr int RES_BITS = 8;
  constexpr int FREQ_HZ = 5000;

  bool locked = false;

  void attach(int channel, int pin) {
    ledcSetup(channel, FREQ_HZ, RES_BITS);
    ledcAttachPin(pin, channel);
  }

  void writeColor(uint8_t r, uint8_t g, uint8_t b) {
    // Red and green are swapped at the point of output: callers still pass/read
    // r as red and g as green, but the physical R and G channels are crossed.
    ledcWrite(CH_R, g);
    ledcWrite(CH_G, r);
    ledcWrite(CH_B, b);
    robotState.eyeR = r;
    robotState.eyeG = g;
    robotState.eyeB = b;
  }
}

namespace EyeLights {
  void begin() {
    attach(CH_R, PIN_EYE_R);
    attach(CH_G, PIN_EYE_G);
    attach(CH_B, PIN_EYE_B);
    writeColor(robotState.eyeR, robotState.eyeG, robotState.eyeB);
  }

  void setColor(uint8_t r, uint8_t g, uint8_t b) {
    if (locked) return;
    writeColor(r, g, b);
  }

  void lock() { locked = true; }
  void unlock() { locked = false; }
  bool isLocked() { return locked; }

  void setColorLocked(uint8_t r, uint8_t g, uint8_t b) { writeColor(r, g, b); }
}

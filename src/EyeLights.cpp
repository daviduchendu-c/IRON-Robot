#include "EyeLights.h"

#include "Pins.h"
#include "RobotState.h"

namespace {
  // Channels 0-3 are used by DriveController.cpp - ESP32-S3's LEDC peripheral
  // only has 8 total, so motors and eye LEDs must share the same budget.
  constexpr int CH_R = 4, CH_G = 5, CH_B = 6, CH_W = 7;
  constexpr int RES_BITS = 8;
  constexpr int FREQ_HZ = 5000;

  bool locked = false;

  void attach(int channel, int pin) {
    ledcSetup(channel, FREQ_HZ, RES_BITS);
    ledcAttachPin(pin, channel);
  }

  void writeColor(uint8_t r, uint8_t g, uint8_t b) {
    ledcWrite(CH_R, r);
    ledcWrite(CH_G, g);
    ledcWrite(CH_B, b);
    robotState.eyeR = r;
    robotState.eyeG = g;
    robotState.eyeB = b;
  }

  void writeWhite(uint8_t brightness) {
    ledcWrite(CH_W, brightness);
    robotState.eyeW = brightness;
  }
}

namespace EyeLights {
  void begin() {
    attach(CH_R, PIN_EYE_R);
    attach(CH_G, PIN_EYE_G);
    attach(CH_B, PIN_EYE_B);
    attach(CH_W, PIN_EYE_W);
    writeColor(robotState.eyeR, robotState.eyeG, robotState.eyeB);
    writeWhite(robotState.eyeW);
  }

  void setColor(uint8_t r, uint8_t g, uint8_t b) {
    if (locked) return;
    writeColor(r, g, b);
  }

  void setWhite(uint8_t brightness) {
    if (locked) return;
    writeWhite(brightness);
  }

  void lock() { locked = true; }
  void unlock() { locked = false; }
  bool isLocked() { return locked; }

  void setColorLocked(uint8_t r, uint8_t g, uint8_t b) { writeColor(r, g, b); }
  void setWhiteLocked(uint8_t brightness) { writeWhite(brightness); }
}

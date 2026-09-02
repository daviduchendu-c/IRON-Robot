#include "DriveController.h"

#include <Arduino.h>

#include "Config.h"
#include "Pins.h"

namespace {
  // ESP32-S3's LEDC peripheral only has 8 independent PWM channels, and 4 are
  // needed for the eye LEDs (EyeLights.cpp) - so motors share channels by
  // fanning each channel's signal out to both the front and rear pin on its
  // side/direction via the GPIO matrix, instead of one channel per pin.
  constexpr int CH_LEFT_FWD = 0;
  constexpr int CH_LEFT_REV = 1;
  constexpr int CH_RIGHT_FWD = 2;
  constexpr int CH_RIGHT_REV = 3;

  void attachChannel(int channel, int pinA, int pinB) {
    ledcSetup(channel, Config::MOTOR_PWM_FREQ, Config::MOTOR_PWM_RESOLUTION);
    ledcAttachPin(pinA, channel);
    ledcAttachPin(pinB, channel);
  }

  void driveChannelPair(int forwardChannel, int reverseChannel, int speed) {
    speed = constrain(speed, -255, 255);
    if (speed >= 0) {
      ledcWrite(forwardChannel, speed);
      ledcWrite(reverseChannel, 0);
    } else {
      ledcWrite(forwardChannel, 0);
      ledcWrite(reverseChannel, -speed);
    }
  }
}

namespace Drive {
  void begin() {
    attachChannel(CH_LEFT_FWD, PIN_FL_IN1, PIN_RL_IN1);
    attachChannel(CH_LEFT_REV, PIN_FL_IN2, PIN_RL_IN2);
    // Right side's forward/reverse channels are swapped here to correct for
    // that side spinning opposite to the left when both are told "forward"
    // (was pivoting instead of driving straight - see docs/Iron.md Section 9.4).
    attachChannel(CH_RIGHT_FWD, PIN_FR_IN2, PIN_RR_IN2);
    attachChannel(CH_RIGHT_REV, PIN_FR_IN1, PIN_RR_IN1);
    stop();
  }

  void setSides(int leftSpeed, int rightSpeed) {
    driveChannelPair(CH_LEFT_FWD, CH_LEFT_REV, leftSpeed);
    driveChannelPair(CH_RIGHT_FWD, CH_RIGHT_REV, rightSpeed);
  }

  void setArcade(float x, float y) {
    x = constrain(x, -1.0f, 1.0f);
    y = constrain(y, -1.0f, 1.0f);
    int left  = constrain((int)((y + x) * 255), -255, 255);
    int right = constrain((int)((y - x) * 255), -255, 255);
    setSides(left, right);
  }

  void stop() {
    setSides(0, 0);
  }
}

#include "ServoRig.h"

#include <Adafruit_PWMServoDriver.h>
#include <Arduino.h>
#include <Wire.h>

#include "Config.h"
#include "RobotState.h"

namespace {
  Adafruit_PWMServoDriver pwm(Config::PCA9685_ADDR);

  unsigned long hatchCloseAtMs = 0;
  bool hatchAutoCloseArmed = false;

  int angleToPulse(int deg) {
    deg = constrain(deg, 0, 180);
    return map(deg, 0, 180, Config::SERVO_PULSE_MIN, Config::SERVO_PULSE_MAX);
  }
}

namespace ServoRig {
  void begin() {
    Wire.beginTransmission(Config::PCA9685_ADDR);
    if (Wire.endTransmission() != 0) {
      Serial.println("ServoRig: PCA9685 NOT found on I2C bus - check wiring/address");
    } else {
      Serial.println("ServoRig: PCA9685 found on I2C bus");
    }

    pwm.begin();
    pwm.setPWMFreq(Config::SERVO_PWM_FREQ);

    if (Config::CALIBRATE_SERVOS_ON_BOOT) {
      centerAll();
      Serial.println("ServoRig: CALIBRATION MODE - all channels held at 90deg, mount horns/linkages now");
      return;
    }

    setPan(robotState.panDeg);
    setTilt(robotState.tiltDeg);
    setHatch(false);
    Serial.println("ServoRig: pan/tilt centered, hatch closed");
  }

  void setPan(int deg) {
    deg = constrain(deg, Config::PAN_MIN_DEG, Config::PAN_MAX_DEG);
    int pulse = angleToPulse(deg);
    Serial.printf("ServoRig::setPan(%d) -> pulse=%d on ch%d\n", deg, pulse, Config::PCA_CH_PAN);
    pwm.setPWM(Config::PCA_CH_PAN, 0, pulse);
    robotState.panDeg = deg;
  }

  void setTilt(int deg) {
    deg = constrain(deg, Config::TILT_MIN_DEG, Config::TILT_MAX_DEG);
    int pulse = angleToPulse(deg);
    Serial.printf("ServoRig::setTilt(%d) -> pulse=%d on ch%d\n", deg, pulse, Config::PCA_CH_TILT);
    pwm.setPWM(Config::PCA_CH_TILT, 0, pulse);
    robotState.tiltDeg = deg;
  }

  void setHatch(bool open) {
    int deg = open ? Config::HATCH_OPEN_DEG : Config::HATCH_CLOSED_DEG;
    int pulse = angleToPulse(deg);
    Serial.printf("ServoRig::setHatch(%s) -> deg=%d pulse=%d on ch%d\n", open ? "open" : "closed", deg, pulse, Config::PCA_CH_HATCH);
    pwm.setPWM(Config::PCA_CH_HATCH, 0, pulse);
    robotState.hatchOpen = open;
    hatchAutoCloseArmed = false; // an explicit command outranks a pending auto-close
  }

  void openHatchTimed(unsigned long autoCloseMs) {
    setHatch(true); // clears the flag, so arm afterwards
    hatchCloseAtMs = millis() + autoCloseMs;
    hatchAutoCloseArmed = true;
  }

  void tick() {
    // Signed compare so the timer still fires correctly across millis() rollover.
    if (hatchAutoCloseArmed && (long)(millis() - hatchCloseAtMs) >= 0) {
      Serial.println("ServoRig: hatch auto-close");
      setHatch(false);
    }
  }

  void centerAll() {
    int pulse = angleToPulse(90);
    Serial.printf("ServoRig::centerAll() -> pulse=%d on ch%d (pan), ch%d (tilt), ch%d (hatch)\n",
                  pulse, Config::PCA_CH_PAN, Config::PCA_CH_TILT, Config::PCA_CH_HATCH);
    pwm.setPWM(Config::PCA_CH_PAN, 0, pulse);
    pwm.setPWM(Config::PCA_CH_TILT, 0, pulse);
    pwm.setPWM(Config::PCA_CH_HATCH, 0, pulse);
  }
}

#include "ServoRig.h"

#include <ESP32Servo.h>

#include "Config.h"
#include "Pins.h"
#include "RobotState.h"

namespace {
  Servo panServo;
  Servo tiltServo;
}

namespace ServoRig {
  void begin() {
    panServo.setPeriodHertz(50);
    tiltServo.setPeriodHertz(50);
    panServo.attach(PIN_SERVO_PAN, Config::SERVO_PULSE_MIN_US, Config::SERVO_PULSE_MAX_US);
    tiltServo.attach(PIN_SERVO_TILT, Config::SERVO_PULSE_MIN_US, Config::SERVO_PULSE_MAX_US);

    if (Config::CALIBRATE_SERVOS_ON_BOOT) {
      centerAll();
      Serial.println("ServoRig: CALIBRATION MODE - all channels held at 90deg, mount horns/linkages now");
      return;
    }

    setPan(robotState.panDeg);
    setTilt(robotState.tiltDeg);
    Serial.println("ServoRig: pan/tilt centered");
  }

  void setPan(int deg) {
    deg = constrain(deg, Config::PAN_MIN_DEG, Config::PAN_MAX_DEG);
    Serial.printf("ServoRig::setPan(%d) -> GPIO%d\n", deg, PIN_SERVO_PAN);
    panServo.write(deg);
    robotState.panDeg = deg;
  }

  void setTilt(int deg) {
    deg = constrain(deg, Config::TILT_MIN_DEG, Config::TILT_MAX_DEG);
    Serial.printf("ServoRig::setTilt(%d) -> GPIO%d\n", deg, PIN_SERVO_TILT);
    tiltServo.write(deg);
    robotState.tiltDeg = deg;
  }

  void centerAll() {
    Serial.printf("ServoRig::centerAll() -> 90deg on GPIO%d (pan), GPIO%d (tilt)\n",
                  PIN_SERVO_PAN, PIN_SERVO_TILT);
    panServo.write(90);
    tiltServo.write(90);
  }
}

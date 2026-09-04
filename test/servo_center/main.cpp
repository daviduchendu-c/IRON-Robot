#include <Arduino.h>
#include <ESP32Servo.h>

#include "Config.h"
#include "Pins.h"

namespace {
Servo panServo;
Servo tiltServo;
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("Servo center test starting...");

  panServo.setPeriodHertz(50);
  tiltServo.setPeriodHertz(50);
  panServo.attach(PIN_SERVO_PAN, Config::SERVO_PULSE_MIN_US, Config::SERVO_PULSE_MAX_US);
  tiltServo.attach(PIN_SERVO_TILT, Config::SERVO_PULSE_MIN_US, Config::SERVO_PULSE_MAX_US);

  panServo.write(90);
  tiltServo.write(90);

  Serial.println("Pan and tilt servos centered at 90 degrees and being held in position.");
}

void loop() {
  // The ESP32's LEDC hardware timer keeps generating the center pulses without
  // further updates from here.
  delay(1000);
}

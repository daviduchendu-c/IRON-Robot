#include <Adafruit_PWMServoDriver.h>
#include <Arduino.h>
#include <Wire.h>

#include "Config.h"
#include "Pins.h"

namespace {
Adafruit_PWMServoDriver pwm(Config::PCA9685_ADDR);

constexpr uint8_t SERVO_CHANNELS[] = {
    Config::PCA_CH_PAN,
    Config::PCA_CH_TILT,
    Config::PCA_CH_HATCH,
};

int angleToPulse(int angleDeg) {
  return map(constrain(angleDeg, 0, 180), 0, 180,
             Config::SERVO_PULSE_MIN, Config::SERVO_PULSE_MAX);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("Servo center test starting...");

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.beginTransmission(Config::PCA9685_ADDR);
  if (Wire.endTransmission() != 0) {
    Serial.println("ERROR: PCA9685 not found. Check power, SDA, SCL, and address.");
    return;
  }

  pwm.begin();
  pwm.setPWMFreq(Config::SERVO_PWM_FREQ);
  delay(10);

  const int centerPulse = angleToPulse(90);
  for (uint8_t channel : SERVO_CHANNELS) {
    pwm.setPWM(channel, 0, centerPulse);
    Serial.printf("Channel %u centered at 90 degrees (pulse %d)\n", channel,
                  centerPulse);
  }

  Serial.println("All configured servos are centered and being held in position.");
}

void loop() {
  // The PCA9685 continues generating the center pulses without further updates.
  delay(1000);
}

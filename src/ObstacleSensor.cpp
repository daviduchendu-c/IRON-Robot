#include "ObstacleSensor.h"

#include <Arduino.h>

#include "Pins.h"

namespace {
  constexpr unsigned long ECHO_TIMEOUT_US = 25000; // ~4.3m round trip, well past the sensor's usable range
  constexpr float US_TO_MM = 0.343f; // speed of sound (~343 m/s) as mm per microsecond of round trip
}

namespace ObstacleSensor {
  void begin() {
    pinMode(PIN_ULTRASONIC_TRIG, OUTPUT);
    pinMode(PIN_ULTRASONIC_ECHO, INPUT);
    digitalWrite(PIN_ULTRASONIC_TRIG, LOW);
  }

  int readDistanceMm() {
    digitalWrite(PIN_ULTRASONIC_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(PIN_ULTRASONIC_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_ULTRASONIC_TRIG, LOW);

    unsigned long durationUs = pulseIn(PIN_ULTRASONIC_ECHO, HIGH, ECHO_TIMEOUT_US);
    if (durationUs == 0) return -1; // out of range/no echo

    return static_cast<int>((durationUs * US_TO_MM) / 2.0f);
  }
}

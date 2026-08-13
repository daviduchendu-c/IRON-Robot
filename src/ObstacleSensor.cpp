#include "ObstacleSensor.h"

#include <Adafruit_VL53L0X.h>

namespace {
  Adafruit_VL53L0X sensor;
}

namespace ObstacleSensor {
  void begin() {
    sensor.begin();
  }

  int readDistanceMm() {
    VL53L0X_RangingMeasurementData_t measurement;
    sensor.rangingTest(&measurement, false);
    if (measurement.RangeStatus == 4) return -1; // out of range
    return measurement.RangeMilliMeter;
  }
}

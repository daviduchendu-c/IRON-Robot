#include <Arduino.h>

#include "Mic.h"
#include "Speaker.h"

// Standalone INMP441 <-> MAX98357A bench test (Implementation.md Stage 8).
// Records a few seconds from the mic and immediately plays it back through the
// speaker, confirming both I2S peripherals work concurrently without bus conflicts
// and that the mic gain/wiring is sane before the full voice pipeline is brought up.
//   pio run -e mic-speaker-loopback-test -t upload -t monitor
namespace {
  constexpr uint16_t LOOPBACK_MS = 3000;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("Mic <-> Speaker loopback test starting...");

  Speaker::begin();
  Mic::begin();

  Serial.println("Ready. Speak near the mic after each 'recording' message.");
}

void loop() {
  Serial.println("---");
  delay(1000); // gives you a moment to start talking before capture begins
  Mic::loopbackTest(LOOPBACK_MS);
  delay(2000); // pause between rounds so playback fully drains before the next capture
}

#pragma once

#include <Arduino.h>

// The cloud voice assistant (docs/Iron.md Section 7.3, Implementation.md Stage 11):
// record a query from the INMP441, send it to Gemini for transcription and an answer,
// and speak the answer back through the MAX98357A using ElevenLabs streaming TTS.
//
// A session is two HTTPS round-trips and takes seconds (Section 7.5 budgets 9-18s),
// so it runs on its own FreeRTOS task pinned to core 0 - loop() keeps driving and
// avoiding obstacles throughout, which is Stage 13's non-blocking requirement.
//
// That task deliberately touches only I2S, the phase flag and the network. It never
// touches the I2C bus (used by loop() to talk to the PCA9685) and never paints
// the LEDs: anything that has to move a servo is queued as an intent, and the phase
// LEDs are drawn by tick() on the main loop.
namespace VoiceAssistant {
  enum class Phase : uint8_t { IDLE, LISTENING, THINKING, SPEAKING, FAILED };

  // Allocates the PSRAM query buffer and starts the pipeline task.
  void begin();

  // Main-loop half of the assistant: paints the phase LEDs and runs queued intents.
  void tick();

  // Starts a session. trigger is just a label for the serial log ("touch", "web").
  // Returns false if a session is already running or the assistant failed to
  // initialize; an unreachable cloud or missing API key is reported through phase()
  // and error() instead, so the robot announces unavailability rather than hanging
  // (docs/Iron.md Section 6: no internet -> voice assistant disabled).
  bool ask(const char* trigger);

  bool busy();
  Phase phase();
  const char* phaseName();

  // Snapshots for the web UI. Taken under a mutex - the pipeline task writes these
  // from the other core while the async web server reads them.
  String transcript();
  String reply();
  String error();
  unsigned long lastLatencyMs(); // last completed session, query end -> speech start
}

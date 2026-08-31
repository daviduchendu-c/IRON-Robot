#pragma once

#include <Arduino.h>

// Captures raw audio from the INMP441 mic (I2S0, docs/Iron.md Section 7.1): the
// Stage 8 record/playback bench test, and the Stage 11 voice-query capture that
// feeds the cloud speech-to-text call.
namespace Mic {
  struct Capture {
    int frames = 0;         // mono frames actually written to the destination buffer
    int peak = 0;           // loudest filtered sample before gain - the real signal level
    int noiseFloor = 0;     // room level measured during the settle window
    float gain = 1.0f;      // normalization applied so the loudest moment nears full scale
    bool hitMaxLength = false; // true if the query was cut off by the buffer, not by silence
  };

  void begin();

  // Records one spoken query into dest: drops the settle window (measuring the room
  // while it does), stores audio until Config::VOICE_SILENCE_MS of quiet or maxFrames,
  // then high-passes and peak-normalizes it for upload.
  //
  // Blocking for as long as the speaker is talking - call it from the voice task, not
  // from loop(). Returns frames == 0 if the mic is unavailable or already in use.
  Capture recordUtterance(int16_t* dest, int maxFrames);

  // Records durationMs of mono 16-bit audio and immediately plays it back through
  // Speaker - confirms both I2S peripherals work concurrently without bus conflicts.
  void loopbackTest(uint16_t durationMs);
}

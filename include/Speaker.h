#pragma once

#include <Arduino.h>

// Drives the MAX98357A amp (I2S1, docs/Iron.md Section 7.1) with short synthesized
// tones only - e.g. Static mode's blink chirp. This is not the Stage 11 cloud-TTS
// playback path, which will stream real audio to the same amp once it exists.
namespace Speaker {
  void begin();
  void chirp(uint16_t freqHz, uint16_t durationMs, float volume);
  // Plays a mono 16-bit PCM buffer (frameCount samples) at Config::SPEAKER_SAMPLE_RATE -
  // used by Mic's Stage 8 loopback test to play back a raw recording.
  void playPCM(const int16_t* samples, int frameCount);
}

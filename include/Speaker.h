#pragma once

#include <Arduino.h>

// Drives the MAX98357A amp (I2S1, docs/Iron.md Section 7.1): short synthesized tones
// (Static mode's blink chirp, the voice-session cues) and the Stage 11 streaming
// playback path that pushes cloud TTS audio out as it arrives off the socket.
namespace Speaker {
  void begin();
  void chirp(uint16_t freqHz, uint16_t durationMs, float volume);
  // Plays a mono 16-bit PCM buffer (frameCount samples) at Config::SPEAKER_SAMPLE_RATE -
  // used by Mic's Stage 8 loopback test to play back a raw recording.
  void playPCM(const int16_t* samples, int frameCount);

  // Pushes a full DMA ring of silence so everything already queued is actually shifted
  // out to the amp. i2s_write() only queues, so without this the tail of a short sound
  // is still sitting in DMA when the call returns.
  void drain();

  // Streaming playback, for audio that arrives in pieces rather than as one buffer.
  // sampleRate is applied for the duration of the stream and restored afterwards, so
  // a TTS response at a different rate than the chirps still plays at the right pitch.
  bool streamBegin(uint32_t sampleRate);
  // Mono 16-bit little-endian PCM. Any length is accepted: a sample split across two
  // calls is carried over rather than dropped.
  void streamWrite(const uint8_t* data, size_t len);
  void streamEnd();
}

#include "Mic.h"

#include <driver/i2s.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <math.h>

#include "Config.h"
#include "Pins.h"
#include "Speaker.h"

namespace {
  constexpr i2s_port_t MIC_I2S_PORT = I2S_NUM_0;
  constexpr int CHUNK_FRAMES = 128; // mono frames per i2s_read() call - keeps the stack buffer small

  // How far down to shift the INMP441's 24-bit left-justified word to get a 16-bit
  // sample. 16 discards 8 bits of real resolution and captures quiet; each step down
  // is +6dB of signal without adding noise. 14 suits normal speaking distance, 13
  // clips up close. See the noise notes in test/audio_demo/main.cpp.
  constexpr int MIC_SHIFT = 14;

  // One-pole high-pass, corner ~(1-alpha)*fs/2pi ~= 76Hz at 16kHz. Removes the
  // INMP441's DC offset, which is not sound but would otherwise eat headroom and
  // decide the auto-gain for us.
  constexpr float HP_ALPHA = 0.97f;

  bool ready = false;
  // Two callers can reach the mic: the web UI's loopback test (async server task) and
  // the voice pipeline task. One i2s_read stream cannot serve both, so whoever gets
  // here second is turned away rather than interleaved.
  SemaphoreHandle_t micLock = nullptr;

  bool claimMic() {
    return micLock != nullptr && xSemaphoreTake(micLock, 0) == pdTRUE;
  }

  void releaseMic() {
    if (micLock != nullptr) xSemaphoreGive(micLock);
  }

  // Reads want frames into raw and converts them to clamped 16-bit samples in dest
  // (dest may be null to discard them). Returns frames converted, and folds each
  // sample into a slow DC tracker so peak() reflects sound rather than the offset.
  int readFrames(int32_t* raw, int want, int16_t* dest, float& dc, int& peakOut) {
    size_t bytesRead = 0;
    i2s_read(MIC_I2S_PORT, raw, want * sizeof(int32_t), &bytesRead, portMAX_DELAY);
    const int got = bytesRead / sizeof(int32_t);
    int peak = 0;
    for (int i = 0; i < got; i++) {
      // Clamp rather than cast - a bare (int16_t) cast wraps loud peaks around into
      // harsh noise instead of clipping them.
      const int16_t s = (int16_t)constrain(raw[i] >> MIC_SHIFT, -32768, 32767);
      if (dest != nullptr) dest[i] = s;
      dc += 0.0005f * (s - dc);
      const int mag = abs((int)(s - dc));
      if (mag > peak) peak = mag;
    }
    peakOut = peak;
    return got;
  }
}

namespace Mic {
  void begin() {
    const i2s_config_t config = {
      .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
      .sample_rate = Config::MIC_SAMPLE_RATE,
      .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT, // INMP441 sends 24 bits left-justified in a 32-bit slot
      .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,  // L/R tied to GND selects the left slot
      .communication_format = I2S_COMM_FORMAT_STAND_I2S,
      .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
      .dma_buf_count = 8, // ~64ms of slack at CHUNK_FRAMES, so a busy moment can't drop samples
      .dma_buf_len = CHUNK_FRAMES,
      .use_apll = false,
    };
    const i2s_pin_config_t pins = {
      .bck_io_num = PIN_MIC_SCK,
      .ws_io_num = PIN_MIC_WS,
      .data_out_num = I2S_PIN_NO_CHANGE,
      .data_in_num = PIN_MIC_SD,
    };
    ready = i2s_driver_install(MIC_I2S_PORT, &config, 0, nullptr) == ESP_OK &&
            i2s_set_pin(MIC_I2S_PORT, &pins) == ESP_OK;
    if (ready) {
      micLock = xSemaphoreCreateMutex();
      ready = micLock != nullptr;
    }
    // i2s_driver_install() leaves the peripheral clocking. Stopping it here means every
    // capture below starts from the same known state, and nothing accumulates in the
    // DMA ring between sessions.
    if (ready) i2s_stop(MIC_I2S_PORT);
    Serial.println(ready ? "Mic: I2S0 ready" : "Mic: I2S0 init FAILED - check wiring/pins");
  }

  Capture recordUtterance(int16_t* dest, int maxFrames) {
    Capture out;
    if (!ready || dest == nullptr || maxFrames <= 0) return out;
    if (!claimMic()) {
      Serial.println("Mic: recordUtterance skipped - mic already in use");
      return out;
    }

    i2s_start(MIC_I2S_PORT);

    int32_t raw[CHUNK_FRAMES];
    float dc = 0.0f;
    int chunkPeak = 0;

    // Settle window - discarded. The mic's bias network needs a moment and the DMA ring
    // holds words captured before this session started. Whatever it hears here is, by
    // definition, the room with nobody talking, which is exactly the threshold we need.
    const int settleFrames = (Config::MIC_SAMPLE_RATE * Config::VOICE_SETTLE_MS) / 1000;
    int floorPeak = 0;
    for (int done = 0; done < settleFrames;) {
      const int got = readFrames(raw, min(CHUNK_FRAMES, settleFrames - done), nullptr, dc, chunkPeak);
      if (got <= 0) break;
      if (chunkPeak > floorPeak) floorPeak = chunkPeak;
      done += got;
    }
    const int threshold = max((int)(floorPeak * Config::VOICE_VAD_OPEN_RATIO), Config::VOICE_VAD_MIN_LEVEL);
    out.noiseFloor = floorPeak;

    const unsigned long startedMs = millis();
    unsigned long lastVoiceMs = startedMs;
    int frames = 0;
    while (frames < maxFrames) {
      const int got = readFrames(raw, min(CHUNK_FRAMES, maxFrames - frames), dest + frames, dc, chunkPeak);
      if (got <= 0) break;
      frames += got;

      const unsigned long now = millis();
      if (chunkPeak >= threshold) lastVoiceMs = now;
      if (now - startedMs >= Config::VOICE_MIN_RECORD_MS &&
          now - lastVoiceMs >= Config::VOICE_SILENCE_MS) {
        break;
      }
    }

    i2s_stop(MIC_I2S_PORT);
    out.frames = frames;
    out.hitMaxLength = frames >= maxFrames;

    // Pass 1 - high-pass, and find the real signal peak (post-DC-removal).
    float prevIn = frames > 0 ? (float)dest[0] : 0.0f;
    float hp = 0.0f;
    int peak = 0;
    for (int i = 0; i < frames; i++) {
      const float in = dest[i];
      hp = HP_ALPHA * (hp + in - prevIn);
      prevIn = in;
      dest[i] = (int16_t)hp;
      const int mag = abs((int)hp);
      if (mag > peak) peak = mag;
    }
    out.peak = peak;

    // Pass 2 - normalize. No noise gate: gating chews the leading edge off words,
    // which costs more transcription accuracy than the hiss it removes.
    float gain = 1.0f;
    if (peak > 0) {
      gain = min((Config::VOICE_TARGET_PEAK * 32767.0f) / (float)peak, Config::VOICE_MAX_GAIN);
      gain = max(gain, 1.0f);
    }
    out.gain = gain;
    if (gain > 1.01f) {
      for (int i = 0; i < frames; i++) {
        dest[i] = (int16_t)constrain((float)dest[i] * gain, -32767.0f, 32767.0f);
      }
    }

    releaseMic();
    Serial.printf("Mic: captured %d frames (%lums)%s  floor %d  peak %d  gain x%.1f\n",
                  frames, (unsigned long)((1000L * frames) / Config::MIC_SAMPLE_RATE),
                  out.hitMaxLength ? " [hit max length]" : "", out.noiseFloor, out.peak, out.gain);
    return out;
  }

  void loopbackTest(uint16_t durationMs) {
    if (!ready) {
      Serial.println("Mic: loopbackTest skipped - not initialized");
      return;
    }
    if (!claimMic()) {
      Serial.println("Mic: loopbackTest skipped - mic already in use");
      return;
    }

    const int totalFrames = (Config::MIC_SAMPLE_RATE * durationMs) / 1000;
    int16_t* pcm = (int16_t*)malloc(totalFrames * sizeof(int16_t));
    if (!pcm) {
      Serial.println("Mic: loopbackTest failed - out of memory");
      releaseMic();
      return;
    }

    Serial.printf("Mic: recording %ums...\n", durationMs);
    i2s_start(MIC_I2S_PORT);
    int32_t raw[CHUNK_FRAMES];
    float dc = 0.0f;
    int chunkPeak = 0;
    int framesRecorded = 0;
    while (framesRecorded < totalFrames) {
      const int got = readFrames(raw, min(CHUNK_FRAMES, totalFrames - framesRecorded),
                                pcm + framesRecorded, dc, chunkPeak);
      if (got <= 0) break;
      framesRecorded += got;
    }
    i2s_stop(MIC_I2S_PORT);
    releaseMic();

    Serial.println("Mic: recording done, playing back...");
    Speaker::playPCM(pcm, framesRecorded);
    free(pcm);
    Serial.println("Mic: loopback complete");
  }
}

#include "Speaker.h"

#include <driver/i2s.h>
#include <math.h>

#include "Config.h"
#include "Pins.h"

namespace {
  constexpr i2s_port_t SPEAKER_I2S_PORT = I2S_NUM_1;
  constexpr int CHUNK_FRAMES = 256;  // stereo frames per i2s_write() call - keeps the stack buffer small
  constexpr int DMA_BUF_COUNT = 8;   // ~128ms of ring; also how much silence a drain has to push
  constexpr int DMA_BUF_LEN = CHUNK_FRAMES;

  bool ready = false;

  // Streaming state (Stage 11 TTS playback). Samples are gathered into `stereo` and
  // handed to I2S a chunk at a time; `carry` holds the odd byte when a 16-bit sample
  // straddles two socket reads.
  bool streaming = false;
  uint32_t streamRate = 0;
  int16_t stereo[CHUNK_FRAMES * 2];
  int pendingFrames = 0;
  uint8_t carryByte = 0;
  bool carryValid = false;

  void writeFrames(const int16_t* interleaved, int frames) {
    size_t bytesWritten = 0;
    i2s_write(SPEAKER_I2S_PORT, interleaved, frames * 2 * sizeof(int16_t), &bytesWritten, portMAX_DELAY);
  }

  void flushPending() {
    if (pendingFrames == 0) return;
    writeFrames(stereo, pendingFrames);
    pendingFrames = 0;
  }

  void pushSample(int16_t sample) {
    stereo[pendingFrames * 2] = sample;
    stereo[pendingFrames * 2 + 1] = sample; // identical on both channels - mono wiring works either way
    if (++pendingFrames >= CHUNK_FRAMES) flushPending();
  }
}

namespace Speaker {
  void begin() {
    const i2s_config_t config = {
      .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
      .sample_rate = Config::SPEAKER_SAMPLE_RATE,
      .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
      .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
      .communication_format = I2S_COMM_FORMAT_STAND_I2S,
      .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
      .dma_buf_count = DMA_BUF_COUNT,
      .dma_buf_len = DMA_BUF_LEN,
      .use_apll = false,
      .tx_desc_auto_clear = true, // zero the DMA buffer on underrun instead of buzzing the last one
    };
    const i2s_pin_config_t pins = {
      .bck_io_num = PIN_SPK_BCLK,
      .ws_io_num = PIN_SPK_LRC,
      .data_out_num = PIN_SPK_DIN,
      .data_in_num = I2S_PIN_NO_CHANGE,
    };
    ready = i2s_driver_install(SPEAKER_I2S_PORT, &config, 0, nullptr) == ESP_OK &&
            i2s_set_pin(SPEAKER_I2S_PORT, &pins) == ESP_OK;
    streamRate = Config::SPEAKER_SAMPLE_RATE;
    Serial.println(ready ? "Speaker: I2S1 ready" : "Speaker: I2S1 init FAILED - check wiring/pins");
  }

  void chirp(uint16_t freqHz, uint16_t durationMs, float volume) {
    if (!ready) return;

    const int totalFrames = (Config::SPEAKER_SAMPLE_RATE * durationMs) / 1000;
    const int envelopeFrames = max(1, Config::SPEAKER_SAMPLE_RATE / 125); // ~8ms fade in/out, avoids clicks
    const float peak = volume * 32767.0f;
    int16_t chunk[CHUNK_FRAMES * 2]; // interleaved L/R - identical on both so mono wiring is fine either way

    for (int frame = 0; frame < totalFrames; frame += CHUNK_FRAMES) {
      int framesHere = min(CHUNK_FRAMES, totalFrames - frame);
      for (int i = 0; i < framesHere; i++) {
        int n = frame + i;
        float envelope = 1.0f;
        if (n < envelopeFrames) envelope = (float)n / envelopeFrames;
        else if (n > totalFrames - envelopeFrames) envelope = (float)(totalFrames - n) / envelopeFrames;
        int16_t sample = (int16_t)(sinf(2.0f * PI * freqHz * n / Config::SPEAKER_SAMPLE_RATE) * peak * envelope);
        chunk[i * 2] = sample;
        chunk[i * 2 + 1] = sample;
      }
      writeFrames(chunk, framesHere);
    }
  }

  void playPCM(const int16_t* samples, int frameCount) {
    if (!ready) return;

    int16_t chunk[CHUNK_FRAMES * 2];
    for (int frame = 0; frame < frameCount; frame += CHUNK_FRAMES) {
      int framesHere = min(CHUNK_FRAMES, frameCount - frame);
      for (int i = 0; i < framesHere; i++) {
        chunk[i * 2] = samples[frame + i];
        chunk[i * 2 + 1] = samples[frame + i];
      }
      writeFrames(chunk, framesHere);
    }
    drain();
  }

  void drain() {
    if (!ready) return;
    static int16_t silence[CHUNK_FRAMES * 2] = {0};
    // One extra pass beyond the ring size, so the last real sample is guaranteed to have
    // been clocked out rather than merely queued.
    for (int i = 0; i <= DMA_BUF_COUNT; i++) writeFrames(silence, CHUNK_FRAMES);
  }

  bool streamBegin(uint32_t sampleRate) {
    if (!ready) return false;
    pendingFrames = 0;
    carryValid = false;
    if (sampleRate != streamRate) {
      // i2s_set_sample_rates (plural) is the legacy-driver name for this.
      if (i2s_set_sample_rates(SPEAKER_I2S_PORT, sampleRate) != ESP_OK) {
        Serial.printf("Speaker: could not switch to %uHz\n", (unsigned)sampleRate);
        return false;
      }
      streamRate = sampleRate;
    }
    streaming = true;
    return true;
  }

  void streamWrite(const uint8_t* data, size_t len) {
    if (!streaming || data == nullptr) return;

    size_t i = 0;
    if (carryValid && len > 0) {
      pushSample((int16_t)((uint16_t)carryByte | ((uint16_t)data[0] << 8)));
      carryValid = false;
      i = 1;
    }
    for (; i + 1 < len; i += 2) {
      pushSample((int16_t)((uint16_t)data[i] | ((uint16_t)data[i + 1] << 8)));
    }
    if (i < len) {
      carryByte = data[i];
      carryValid = true;
    }
  }

  void streamEnd() {
    if (!streaming) return;
    flushPending();
    drain();
    streaming = false;
    carryValid = false;
    if (streamRate != (uint32_t)Config::SPEAKER_SAMPLE_RATE) {
      i2s_set_sample_rates(SPEAKER_I2S_PORT, Config::SPEAKER_SAMPLE_RATE);
      streamRate = Config::SPEAKER_SAMPLE_RATE;
    }
  }
}

#include "Speaker.h"

#include <driver/i2s.h>
#include <math.h>

#include "Config.h"
#include "Pins.h"

namespace {
  constexpr i2s_port_t SPEAKER_I2S_PORT = I2S_NUM_1;
  constexpr int CHUNK_FRAMES = 64; // stereo frames per i2s_write() call - keeps the stack buffer small

  bool ready = false;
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
      .dma_buf_count = 4,
      .dma_buf_len = 128,
      .use_apll = false,
    };
    const i2s_pin_config_t pins = {
      .bck_io_num = PIN_SPK_BCLK,
      .ws_io_num = PIN_SPK_LRC,
      .data_out_num = PIN_SPK_DIN,
      .data_in_num = I2S_PIN_NO_CHANGE,
    };
    ready = i2s_driver_install(SPEAKER_I2S_PORT, &config, 0, nullptr) == ESP_OK &&
            i2s_set_pin(SPEAKER_I2S_PORT, &pins) == ESP_OK;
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
      size_t bytesWritten = 0;
      i2s_write(SPEAKER_I2S_PORT, chunk, framesHere * 2 * sizeof(int16_t), &bytesWritten, portMAX_DELAY);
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
      size_t bytesWritten = 0;
      i2s_write(SPEAKER_I2S_PORT, chunk, framesHere * 2 * sizeof(int16_t), &bytesWritten, portMAX_DELAY);
    }
  }
}

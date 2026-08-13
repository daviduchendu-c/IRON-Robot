#include "Mic.h"

#include <driver/i2s.h>

#include "Config.h"
#include "Pins.h"
#include "Speaker.h"

namespace {
  constexpr i2s_port_t MIC_I2S_PORT = I2S_NUM_0;
  constexpr int CHUNK_FRAMES = 64; // mono frames per i2s_read() call - keeps the stack buffer small

  bool ready = false;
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
      .dma_buf_count = 4,
      .dma_buf_len = 256,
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
    Serial.println(ready ? "Mic: I2S0 ready" : "Mic: I2S0 init FAILED - check wiring/pins");
  }

  void loopbackTest(uint16_t durationMs) {
    if (!ready) {
      Serial.println("Mic: loopbackTest skipped - not initialized");
      return;
    }

    const int totalFrames = (Config::MIC_SAMPLE_RATE * durationMs) / 1000;
    int16_t* pcm = (int16_t*)malloc(totalFrames * sizeof(int16_t));
    if (!pcm) {
      Serial.println("Mic: loopbackTest failed - out of memory");
      return;
    }

    Serial.printf("Mic: recording %ums...\n", durationMs);
    int32_t raw[CHUNK_FRAMES];
    int framesRecorded = 0;
    while (framesRecorded < totalFrames) {
      int framesHere = min(CHUNK_FRAMES, totalFrames - framesRecorded);
      size_t bytesRead = 0;
      i2s_read(MIC_I2S_PORT, raw, framesHere * sizeof(int32_t), &bytesRead, portMAX_DELAY);
      int gotFrames = bytesRead / sizeof(int32_t);
      for (int i = 0; i < gotFrames; i++) {
        // Keep the most-significant 16 bits of the left-justified 24-bit sample. If playback
        // sounds too quiet/loud, this shift is the first thing to tune - varies slightly by unit.
        pcm[framesRecorded + i] = (int16_t)(raw[i] >> 16);
      }
      framesRecorded += gotFrames;
    }

    Serial.println("Mic: recording done, playing back...");
    Speaker::playPCM(pcm, totalFrames);
    free(pcm);
    Serial.println("Mic: loopback complete");
  }
}

#pragma once
// BobNet's speaker: a MAX98357A amplifier board on I2S, playing "A Bob is born!" in the background.
// The I2S code is the one tested on ADAC with the Project 1 gateway (NeuroEvo src/gateway/Sound.h).
//
// I2S ("I-squared-S") is a 3-wire digital audio link: BCLK (bit clock), LRC (left/right clock) and
// DIN (data). Wiring: BCLK to GPIO 4, LRC to GPIO 5, DIN to GPIO 6, VIN to 5V, GND to GND.
// The clip is built into the firmware (board_build.embed_files in platformio.ini).
#include <Arduino.h>
#include <esp_idf_version.h>
#if ESP_IDF_VERSION_MAJOR >= 5
#include <driver/i2s_std.h>
#else
#include <driver/i2s.h>
#endif

#include "Wav.h"   // NeuroEvo's lib/GatewaySound: reads the WAV file's header

// Start and end of the clip inside the firmware; PlatformIO names them after the file's path.
extern const uint8_t kBornWavStart[] asm("_binary_data_sounds_arrival_bob_wav_start");
extern const uint8_t kBornWavEnd[] asm("_binary_data_sounds_arrival_bob_wav_end");

namespace sound {

constexpr int kBclk = 4, kLrc = 5, kDout = 6;
constexpr int32_t kVolume = 128;   // 0 = silent .. 256 = full
constexpr size_t kChunk = 256;     // samples copied per write

static gwsound::WavInfo born;
static TaskHandle_t task = nullptr;
static volatile bool busy = false;   // volatile: written by the sound task, read by loop()
static bool muted = false;

#if ESP_IDF_VERSION_MAJOR >= 5
static i2s_chan_handle_t tx = nullptr;

static bool openI2s(uint32_t rate) {
    i2s_chan_config_t cc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    cc.auto_clear = true;   // send silence, not old samples, when nothing new is written
    if (i2s_new_channel(&cc, &tx, nullptr) != ESP_OK) return false;
    i2s_std_config_t sc = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(rate),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {.mclk = I2S_GPIO_UNUSED,
                     .bclk = gpio_num_t(kBclk),
                     .ws = gpio_num_t(kLrc),
                     .dout = gpio_num_t(kDout),
                     .din = I2S_GPIO_UNUSED,
                     .invert_flags = {.mclk_inv = false, .bclk_inv = false, .ws_inv = false}},
    };
    return i2s_channel_init_std_mode(tx, &sc) == ESP_OK && i2s_channel_enable(tx) == ESP_OK;
}
static void write(const void* data, size_t bytes) {
    size_t written = 0;
    i2s_channel_write(tx, data, bytes, &written, portMAX_DELAY);
}
#else
static bool openI2s(uint32_t rate) {
    i2s_config_t cfg = {};
    cfg.mode = i2s_mode_t(I2S_MODE_MASTER | I2S_MODE_TX);
    cfg.sample_rate = rate;
    cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    cfg.dma_buf_count = 4;   // DMA: the I2S hardware reads these buffers on its own
    cfg.dma_buf_len = kChunk;
    cfg.tx_desc_auto_clear = true;
    if (i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr) != ESP_OK) return false;
    i2s_pin_config_t p = {};
    p.mck_io_num = I2S_PIN_NO_CHANGE;
    p.bck_io_num = kBclk;
    p.ws_io_num = kLrc;
    p.data_out_num = kDout;
    p.data_in_num = I2S_PIN_NO_CHANGE;
    return i2s_set_pin(I2S_NUM_0, &p) == ESP_OK;
}
static void write(const void* data, size_t bytes) {
    size_t written = 0;
    i2s_write(I2S_NUM_0, data, bytes, &written, portMAX_DELAY);
}
#endif

// Its own FreeRTOS task (a second little program beside loop()), so BobNet keeps listening while it talks.
static void run(void*) {
    static int16_t buf[kChunk * 2];   // left and right
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // sleep until play() wakes us
        for (size_t done = 0; done < born.frames;) {
            const size_t n = born.frames - done < kChunk ? born.frames - done : kChunk;
            for (size_t i = 0; i < n; i++)
                buf[2 * i] = buf[2 * i + 1] = int16_t(int32_t(born.sample(done + i)) * kVolume / 256);
            write(buf, n * 4);
            done += n;
        }
        memset(buf, 0, sizeof buf);   // a short silence pushes the end of the clip out
        for (int i = 0; i < 4; i++) write(buf, sizeof buf);
        busy = false;
    }
}

inline bool begin() {
    if (!gwsound::parseWav(kBornWavStart, size_t(kBornWavEnd - kBornWavStart), born) || born.channels != 1) return false;
    if (!openI2s(born.sampleRate)) return false;
    return xTaskCreatePinnedToCore(run, "sound", 4096, nullptr, 2, &task, ARDUINO_RUNNING_CORE) == pdPASS;
}

// "A Bob is born!". Does nothing while it is already playing, or when muted.
inline void play() {
    if (!task || busy || muted) return;
    busy = true;
    xTaskNotifyGive(task);
}

// Turns sound off or back on until the next restart. True when now off.
inline bool toggleMute() { return muted = !muted; }

}  // namespace sound

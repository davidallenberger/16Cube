#include "I2SInput.h"
#include <esp_err.h>

namespace {
    constexpr int SAMPLE_RATE = AudioAnalysis::SampleRate;
    bool installed = false;
    bool isReady = false;
    size_t openChannels = 0;
    uint32_t lastErrorLog = 0;
}

bool I2SInput::ready() { return isReady; }

bool I2SInput::close() {
    isReady = false;
    if (!installed) {
        return true;
    }
    const esp_err_t err = i2s_driver_uninstall(I2S_NUM_0);
    if (err != ESP_OK) {
        Serial.printf("I2S uninstall failed: %s\n", esp_err_to_name(err));
        return false;
    }
    installed = false;
    return true;
}

bool I2SInput::open(const I2SConverter &converter) {
    if (!close()) {
        return false;
    }

    i2s_config_t config = {};
    // The ESP32 drives the clocks but receives the samples.
    config.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
    config.sample_rate = SAMPLE_RATE;
    config.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
    config.channel_format = converter.slots;
    config.communication_format = converter.format;
    config.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
    config.dma_buf_count = 8;
    config.dma_buf_len = 64;
    config.use_apll = converter.useApll;
    config.tx_desc_auto_clear = false;
    config.fixed_mclk = 0;
    // Internal divider target only: this drives no pin.
    config.mclk_multiple = I2S_MCLK_MULTIPLE_256;
    config.bits_per_chan = I2S_BITS_PER_CHAN_32BIT;

    i2s_pin_config_t pins = {};
    pins.mck_io_num = I2S_PIN_NO_CHANGE;
    pins.bck_io_num = BIT_CLOCK_PIN;
    pins.ws_io_num = WORD_CLOCK_PIN;
    pins.data_out_num = I2S_PIN_NO_CHANGE;
    pins.data_in_num = converter.dataPin;

    esp_err_t err = i2s_driver_install(I2S_NUM_0, &config, 0, nullptr);
    if (err != ESP_OK) {
        Serial.printf("I2S install failed: %s\n", esp_err_to_name(err));
        return false;
    }
    installed = true;
    err = i2s_set_pin(I2S_NUM_0, &pins);
    if (err != ESP_OK) {
        Serial.printf("I2S pin setup failed: %s\n", esp_err_to_name(err));
        // Keep `installed` accurate if the cleanup itself fails.
        installed = i2s_driver_uninstall(I2S_NUM_0) != ESP_OK;
        return false;
    }

    openChannels = converter.channels;
    lastErrorLog = millis();
    isReady = true;
    Serial.printf("I2S configured: %s, %s, requested fs=%d Hz\n", converter.name,
                  converter.format == I2S_COMM_FORMAT_STAND_MSB ? "left-justified" : "I2S", SAMPLE_RATE);
    if (converter.masterClockPin != I2SConverter::NO_MASTER_CLOCK) {
        Serial.printf("Clock targets: MCLK=%lu Hz on GPIO%d, BCK=%lu Hz, LRCK=%d Hz\n",
                      (unsigned long)SAMPLE_RATE * 256, converter.masterClockPin,
                      (unsigned long)SAMPLE_RATE * 64, SAMPLE_RATE);
        Serial.println("Targets/configuration are not a measurement at the ADC pins.");
    }
    return true;
}

bool I2SInput::read(int32_t *words, size_t frames) {
    const size_t requested = frames * openChannels * sizeof(int32_t);
    size_t received = 0;
    const esp_err_t err = i2s_read(I2S_NUM_0, words, requested, &received, pdMS_TO_TICKS(10));
    if (err == ESP_OK && received == requested) {
        return true;
    }
    if (millis() - lastErrorLog >= 1000) {
        lastErrorLog = millis();
        Serial.printf("I2S read: %s, bytes=%u/%u\n", esp_err_to_name(err), unsigned(received),
                      unsigned(requested));
    }
    return false;
}

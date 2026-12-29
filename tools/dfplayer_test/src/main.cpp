// DFPlayer bring-up test: type commands in the serial monitor, hear the song,
// and see the level the PCM1808 receives. Does not touch saved settings.
//
// Wiring: GPIO17 (labelled TX2) -> DFPlayer RX (pin 2), 1k resistor optional; grounds shared.
#include <Arduino.h>
#include <driver/i2s.h>
#include <math.h>

constexpr int DFPLAYER_TX_PIN = 17; // ESP32 transmits here, into DFPlayer RX
constexpr int RENDER_UART_TX_PIN = 27;
// PCM1808 pins and clocks: same as command-board/src/Pcm1808.h and I2SInput.h.
constexpr int ADC_SCKI = 4, ADC_BCK = 22, ADC_WS = 23, ADC_DATA = 5;
constexpr int SAMPLE_RATE = 31250;

int volume = 15; // 0..30
bool meterOn = true;

void send(uint8_t command, uint16_t value = 0) {
    uint8_t f[10] = {0x7E, 0xFF, 0x06, command, 0x00,
                     uint8_t(value >> 8), uint8_t(value), 0, 0, 0xEF};
    uint16_t sum = 0;
    for (int i = 1; i <= 6; ++i) sum += f[i];
    sum = uint16_t(0) - sum;
    f[7] = uint8_t(sum >> 8);
    f[8] = uint8_t(sum);
    Serial1.write(f, sizeof(f));
    delay(100); // the player drops commands sent back to back
}

void setVolume(int v) {
    volume = constrain(v, 0, 30);
    send(0x06, volume);
    Serial.printf("volume %d of 30\n", volume);
}

void help() {
    Serial.println("\nDFPlayer test. Type a command, then Enter:");
    Serial.println("  1      left/right test tone: 5 s left, 5 s right, 5 s both");
    Serial.println("  2..6   Levels, Sandstorm, In Da Club, Superstition, Veridis Quo");
    Serial.println("  s stop   p pause   r resume   + louder   - quieter   v15 set volume");
    Serial.println("  m level meter on/off   i start the player again   ? help\n");
}

void startPlayer() {
    send(0x09, 2); // source: microSD card
    delay(300);
    setVolume(volume);
}

void run(const String &line) {
    const int n = line.toInt();
    if (n >= 1 && n <= 9999) {
        send(0x12, n); // play /mp3/NNNN.mp3
        Serial.printf("sent: play /mp3/%04d.mp3\n", n);
        return;
    }
    switch (line[0]) {
    case 's': send(0x16); Serial.println("sent: stop"); break;
    case 'p': send(0x0E); Serial.println("sent: pause"); break;
    case 'r': send(0x0D); Serial.println("sent: resume"); break;
    case '+': setVolume(volume + 2); break;
    case '-': setVolume(volume - 2); break;
    case 'v': setVolume(line.substring(1).toInt()); break;
    case 'm': meterOn = !meterOn; break;
    case 'i': startPlayer(); break;
    default: help();
    }
}

bool startAdc() {
    ledcSetup(0, 8000000, 2);
    ledcAttachPin(ADC_SCKI, 0);
    ledcWrite(0, 2);
    i2s_config_t c = {};
    c.mode = i2s_mode_t(I2S_MODE_MASTER | I2S_MODE_RX);
    c.sample_rate = SAMPLE_RATE;
    c.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
    c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    c.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
    c.dma_buf_count = 8;
    c.dma_buf_len = 64;
    c.mclk_multiple = I2S_MCLK_MULTIPLE_256;
    c.bits_per_chan = I2S_BITS_PER_CHAN_32BIT;
    i2s_pin_config_t p = {};
    p.mck_io_num = I2S_PIN_NO_CHANGE;
    p.bck_io_num = ADC_BCK;
    p.ws_io_num = ADC_WS;
    p.data_out_num = I2S_PIN_NO_CHANGE;
    p.data_in_num = ADC_DATA;
    return i2s_driver_install(I2S_NUM_0, &c, 0, nullptr) == ESP_OK &&
           i2s_set_pin(I2S_NUM_0, &p) == ESP_OK;
}

// Level of each channel over one second, in dB below the ADC's maximum.
void meter() {
    static double sum[2], square[2];
    static int32_t peak[2];
    static uint32_t frames;
    int32_t words[128];
    size_t bytes = 0;
    i2s_read(I2S_NUM_0, words, sizeof(words), &bytes, pdMS_TO_TICKS(10));
    for (size_t i = 0; i + 1 < bytes / 4; i += 2) {
        for (int ch = 0; ch < 2; ++ch) {
            const int32_t s = words[i + ch] >> 8;
            sum[ch] += s;
            square[ch] += double(s) * s;
            peak[ch] = max(peak[ch], int32_t(abs(s)));
        }
        ++frames;
    }
    if (frames < SAMPLE_RATE) return;
    float db[2];
    for (int ch = 0; ch < 2; ++ch) {
        const double mean = sum[ch] / frames;
        const double rms = sqrt(max(0.0, square[ch] / frames - mean * mean));
        db[ch] = 20 * log10(rms / 8388608.0 + 1e-9);
    }
    if (meterOn) {
        Serial.printf("PCM1808  L %6.1f dB   R %6.1f dB%s\n", db[0], db[1],
                      max(peak[0], peak[1]) > 8300000 ? "   TOO LOUD: turn down" : "");
    }
    for (int ch = 0; ch < 2; ++ch) sum[ch] = square[ch] = peak[ch] = 0;
    frames = 0;
}

void setup() {
    Serial.begin(115200);
    // Hold the line to the render board at UART idle so it sees no junk.
    pinMode(RENDER_UART_TX_PIN, OUTPUT);
    digitalWrite(RENDER_UART_TX_PIN, HIGH);
    Serial1.begin(9600, SERIAL_8N1, -1, DFPLAYER_TX_PIN);
    Serial.println(startAdc() ? "PCM1808 ready" : "PCM1808 setup FAILED");
    delay(3000); // the player needs a moment to read the card
    startPlayer();
    help();
}

void loop() {
    static String line;
    while (Serial.available()) {
        const char c = Serial.read();
        if (c == '\n' || c == '\r') {
            line.trim();
            if (line.length()) run(line);
            line = "";
        } else if (line.length() < 16) {
            line += c;
        }
    }
    meter();
}

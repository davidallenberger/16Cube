#pragma once
#include "I2SInput.h"

/*
 * PCM1808 — executive summary
 *
 * The PCM1808 converts left and right analog audio voltages into digital
 * samples for the ESP32. Its analog circuitry uses 5 V; its digital circuitry
 * uses 3.3 V. On our board, grounding MD0, MD1, and FMT selects slave mode and
 * standard I2S format: the ESP32 supplies the clocks, and the PCM1808 supplies
 * the audio data.
 *
 * Our working configuration uses an 8 MHz system clock, a 31,250 Hz
 * channel-selection clock, and a 2 MHz bit clock. This combination suits the
 * clock-generation approach available with our wiring, avoiding inaccessible
 * native master-clock pins. Each channel supplies signed 24-bit audio inside
 * a 32-bit slot. The ESP32's I2S hardware handles the wire timing; our code
 * reads and normalizes the samples before calculating the visual summaries.
 */

/*
PCM1808 primer -- this board, this wiring, this firmware

1. What the ADC does, and what its power pins mean

The PCM1808 turns two analog audio voltages (left and right) into signed,
24-bit PCM samples. PCM is the stream of numbers representing the waveform;
it is not MP3 compression, an FFT, a volume measurement, or beat detection.
Those visual measurements are calculated later by this program.

VDD is the digital supply, nominally 3.3 V. VCC is the analog-circuit supply,
nominally 5 V. The latter powers the converter's analog circuitry; it does
not mean that audio should swing from 0 to 5 V. Full-scale input is nominally
3 V peak-to-peak at the IC with a 5 V analog supply. Input coupling/biasing
belongs to the analog circuit on the breakout board. Analog and digital
grounds need a common reference, also shared with the ESP32.

2. Our actual connections and clock ownership

MD0, MD1, and FMT are soldered to GND. Therefore the PCM1808 is a slave
using standard I2S. Software cannot override those grounded mode pins.

  Breakout label   Signal                  Connection / owner
  SCK              SCKI / MCLK             GPIO4, ESP32 LEDC hardware output
  LRC              LRCK / WS               GPIO23, ESP32 I2S hardware output
  BCK              BCLK                    GPIO22, ESP32 I2S hardware output
  out / DOUT       Serial audio data       PCM1808 output -> ESP32 GPIO5 input

The ESP32 is the clock master but the data receiver:
I2S_MODE_MASTER | I2S_MODE_RX. Master does not mean sender of audio samples.
If the PCM1808 were configured as master instead, it would derive BCK and
LRCK from its supplied SCKI; the ESP32 would receive those clocks as slave.
SCKI is an input to the PCM1808 in either mode. The PCM1808 does not create
its own system clock. An external oscillator or controller must provide it.

Naming trap: our breakout's SCK is MCLK, whereas the code's
I2SInput::BIT_CLOCK_PIN is BCK. These are different wires, with different frequencies.

3. Three clocks, three jobs -- all must agree

Think of one stereo frame as a pair of sample numbers: left plus right.
The sample rate fs counts these pairs per second, not individual data bits.

LRCK / WS identifies the channel. With our FMT=LOW standard-I2S format,
LOW identifies left and HIGH identifies right. One complete LRCK cycle
contains both channels, so its frequency is fs. It changes state twice per
stereo frame; 48 kHz LRCK does not mean only 48,000 transitions per second.

BCK advances the serial stream by one bit per complete clock cycle.
We allocate 32 bit-times per channel, so one frame uses 2 * 32 = 64 BCK
cycles. Only 24 bits per channel contain PCM1808 sample information.
32-bit slots do not make the ADC a 32-bit converter.

SCKI / MCLK runs the converter's internal engine. The supported ratios are
256, 384, or 512 times fs. Values such as 11.2896, 12.288, and 24.576 MHz
are examples, not a list of the only allowed system-clock frequencies.

For our 32-bit stereo slots and chosen 256-fs MCLK:

  fs / LRCK       BCK = 64 * fs       SCKI = 256 * fs
  44,100 Hz       2,822,400 Hz        11,289,600 Hz
  48,000 Hz       3,072,000 Hz        12,288,000 Hz
  31,250 Hz       2,000,000 Hz         8,000,000 Hz  <- ours

These clocks are not independent just because they have separate wires.
In master mode, the ADC divides SCKI to make its interface clocks. In slave
mode, we must supply a compatible, synchronized set. The ADC does not need
one particular initial phase between LRCK and SCKI, but their relationship
must not drift. Loss of synchronization can mute its output. A nonzero FFT
or a value of 255 alone cannot establish whether the clocking is correct.

4. APLL: a clock generator inside the ESP32, not inside the PCM1808

PLL means phase-locked loop: a circuit that generates a clock from a
reference clock. The ESP32 has a normal PLL-derived clock tree and a
separate Audio PLL (APLL), tunable for audio-friendly frequencies.
Neither the 80 MHz peripheral clock nor the 160 MHz I2S source is an
80/160 MHz crystal; they are derived clocks. A typical ESP32 board has
a 40 MHz crystal reference.

In this legacy driver, use_apll (I2SInput.cpp) chooses the I2S clock source:
  true  -> use the Audio PLL, then divide it for I2S clocks;
  false -> use the normal PLL-derived I2S source (160 MHz on original ESP32).

APLL can help generate standard audio rates accurately. It is not broken
by definition, does not control gain, and does not choose the I2S data format.
It also does not take an incoming GPIO4 clock and lock the ESP32 to it.

Here, GPIO4 is driven by LEDC, a separate PWM peripheral. use_apll affects
I2S BCK/WS generation, not that LEDC output. Selecting APLL cannot magically
synchronize two separately generated clock sets. We leave it false for the
simple PLL-derived clock-divider arrangement described below.

5. Why 31.25 kHz instead of 48 kHz on this wiring?

On the original ESP32, native I2S MCLK output is restricted to GPIO0, GPIO1,
or GPIO3 -- not GPIO2. This is an MCLK-routing restriction, not a restriction
on 48 kHz audio or on the BCK/WS pins. GPIO0 is inconvenient on our board and
is a boot-strapping pin. GPIO1/3 are used by the normal UART0 serial link.
Changing drivers cannot remove that original-chip routing restriction.

We kept the SCKI wire on GPIO4 and use LEDC hardware to generate its clock.
Although its name says LED Control, LEDC is a hardware PWM generator; the
CPU is not toggling GPIO4 in a timing loop. This is an alternative clock
output path, not a software emulation of the audio protocol.

At 48 kHz, 256 * fs requires 12.288 MHz SCKI. Generating that with LEDC's
finite divider precision, while I2S independently generates BCK/WS, can
produce mismatched actual ratios. Merely requesting matching numbers is
insufficient. Native I2S MCLK would keep the clocks in one coordinated path.

At 31,250 Hz the arithmetic is much simpler:
  LEDC: 80 MHz APB / 10 = 8 MHz SCKI.
  I2S:  160 MHz / 20 = 8 MHz internal master-clock target;
        8 MHz / 4 = 2 MHz BCK; 2 MHz / 64 = 31,250 Hz LRCK.
Both peripheral paths derive from the ESP32 clock tree, with exactly
representable target ratios. This is why the present workaround is useful.

LEDC detail: ledcSetup(0, 8000000, 2) requests channel 0, 8 MHz, and a
2-bit PWM counter (4 counts per period). Its timer divider is therefore
80 MHz / (8 MHz * 4) = 2.5, which is representable by its fractional divider.
The overall divide-by-10 is integer; not every internal divider is integer.
ledcWrite(0, 2) sets 2 of 4 counts HIGH, requesting 50% duty cycle.

These calculations assume the usual 80 MHz APB LEDC source on this original
ESP32/framework setup. They explain the design; they are not oscilloscope
measurements or a blanket claim of zero jitter/perfect phase lock.
The printed LEDC frequency is a configured/calculated value, not a physical
measurement at the ADC. Avoid changing clock sources or power-management
behavior without revisiting the complete clock relationship.

We are not recording at 48 kHz and discarding/resampling samples to 31.25 kHz.
The ADC is clocked to produce 31,250 stereo sample pairs per second from the
start. Analog music from the Bluetooth receiver has no digital sample-rate
requirement imposed on our ADC. The separately connected speakers keep
playing normally; this change neither slows nor changes their playback pitch.

For analysis, Nyquist is 15.625 kHz. The 512-sample FFT window spans
16.384 ms, with approximately 61.04 Hz between FFT frequencies. Each read
adds 256 new samples (8.192 ms); adjacent analysis windows overlap by half.
AudioAnalysis::SampleRate supplies the driver, the FFT and the bass filters,
for the microphone too.
Returning to 48 kHz requires reconsidering SCKI too, not just changing fs.

6. "Justification" on the wire is different from alignment in memory

There are three different questions:
  a. Serial format: when does the sample start relative to a WS transition?
  b. Slot width: how many bit-times are reserved for each channel?
  c. Memory layout: where do the meaningful bits land in the CPU word?

(a) With FMT grounded, standard I2S delays the sample's most-significant
bit (MSB, also the sign bit) by one BCK period after the WS transition.
The transition announces the next channel before its MSB arrives. With
left-justified format, the MSB starts at the channel boundary without that
one-bit delay. "Left" here means aligned to the beginning of a slot; it does
not mean "read only the left audio channel" or "left speaker".

The ESP32 I2S hardware handles that serial delay. Our matching setting is
I2S_COMM_FORMAT_STAND_I2S because LEFT_JUSTIFIED is false.
Do not manually shift samples by one bit to compensate for standard I2S.
A mismatched receiver format can corrupt signs and apparent amplitude.

(b) We use 32-bit slots for both channels: 64 BCK per stereo frame.
The converter still supplies 24 meaningful bits per sample, MSB first.

(c) In this expected capture layout, a signed 24-bit sample occupies bits
31..8 of an int32_t DMA word; the low 8 bits are padding, not more audio.
Thus a sample value of +1 is represented as 0x00000100 in the DMA word,
and -1 as 0xFFFFFF00. This upper-bit placement is compatible with standard
I2S; it does not imply that the wire protocol is left-justified.

For signed sample counts in [-8388608, 8388607], use:
  int32_t sample24 = sample32 >> 8;
The signed right shift is arithmetic on this Xtensa ESP32: it preserves the
sign of negative samples. Shifting uint32_t instead would lose that sign.
Removing eight padding bits and handling I2S's one-bit wire delay are
different operations. AudioDebug.cpp uses the eight-bit shift and checks
padding so the acquired layout can be inspected rather than assumed blindly.

The common processing path converts each signed DMA word to float by dividing
by 2147483648.0f. Full-scale peak therefore corresponds to approximately +/-1.
Volume is RMS of the two channel powers after removing each channel's DC mean.
The single FFT uses the stronger channel over the complete window, avoiding
phase cancellation without doubling FFT work. The separate kick detectors see
each channel once; events from the same stereo hit are combined.
Neither DMA slot number alone proves physical L/R; diagnostics inspect both.

The i2s_std_slot_config_t / I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG in Espressif's examples is
the new driver's way of selecting standard I2S and slot parameters. We
use the legacy <driver/i2s.h> API: communication_format,
bits_per_sample, bits_per_chan, and channel_format specify those choices.
Do not paste new-driver structures into this legacy setup. Its ledcSetup /
ledcAttachPin calls also follow the Arduino-ESP32 2.x API.

7. What changing a setting actually changes

FMT wiring / communication_format: serial bit timing, not sensitivity.
MD0/MD1 / I2S_MODE_MASTER: who drives BCK/WS, not who sends audio samples.
use_apll: ESP32 I2S clock source, not ADC mode or LEDC routing.
AudioAnalysis::SampleRate: actual requested acquisition rate and time scale.
The ui* settings (AudioTuning.h) change only the visuals, never the speakers.

References (manufacturer documentation; figures/tables are worth reading):
TI PCM1808 Rev. B: sections 7.3.2-7.3.5, Tables 1-3, Figure 24, section 9
https://www.ti.com/lit/ds/symlink/pcm1808.pdf
Espressif original-ESP32 I2S: clock sources, MCLK pin limit, Philips/MSB format
https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/i2s.html
Espressif legacy I2S: use_apll and i2s_config_t / i2s_pin_config_t
https://docs.espressif.com/projects/esp-idf/en/v4.4/esp32/api-reference/peripherals/i2s.html
Espressif LEDC: hardware PWM, clocking and frequency/resolution relationship
https://docs.espressif.com/projects/esp-idf/en/v4.4.8/esp32/api-reference/peripherals/ledc.html
Arduino-ESP32 migration: ledcSetup / ledcAttachPin removed in 3.0
https://docs.espressif.com/projects/arduino-esp32/en/latest/migration_guides/2.x_to_3.0.html
*/

// Everything this program needs to know about the chip. Any line-level source
// (Bluetooth receiver, DFPlayer, DJ deck) arrives through it.
namespace Pcm1808 {
    // Breakout SCK/SCKI. The ESP32's own I2S master clock cannot reach this
    // pin, so its LEDC (PWM) hardware makes the clock; see primer section 5.
    constexpr int MASTER_CLOCK_PIN = 4;
    constexpr int DATA_PIN = 5; // Breakout OUT.
    // Hardware contract: MD1=LOW, MD0=LOW (slave), FMT=LOW (I2S).
    // Set this true only if the FMT pin is actually HIGH.
    constexpr bool LEFT_JUSTIFIED = false;
    constexpr bool USE_APLL = false; // The normal 160 MHz-derived path; see primer section 4.

    static const I2SConverter Converter = {
        "PCM1808 stereo", DATA_PIN, MASTER_CLOCK_PIN, 2, I2S_CHANNEL_FMT_RIGHT_LEFT,
        LEFT_JUSTIFIED ? I2S_COMM_FORMAT_STAND_MSB : I2S_COMM_FORMAT_STAND_I2S, USE_APLL};

    // Start the 8 MHz master clock, once at boot. It keeps running in every mode.
    inline void startMasterClock() {
        constexpr int channel = 0;
        const double hz = ledcSetup(channel, 256 * AudioAnalysis::SampleRate, 2);
        ledcAttachPin(MASTER_CLOCK_PIN, channel);
        ledcWrite(channel, 2); // 2 of 4 counts high: a square wave.
        Serial.printf("LEDC configured SCKI=%.0f Hz\n", hz);
    }
}

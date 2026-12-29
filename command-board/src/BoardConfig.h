#pragma once
#define COMMAND_UART_RX 14
#define COMMAND_UART_TX 27
#define COMMAND_DFPLAYER_TX 17 // Labelled TX2; goes to the DFPlayer's RX.
#define COMMAND_BTN_ANIMATION 18
#define COMMAND_BTN_MIC 19
#define COMMAND_BTN_ADC 32
#define COMMAND_BTN_GAME 25
#define COMMAND_BTN_DEPTH 33
// COMMAND_BTN_ADC is the single wired PCM1808/ADC input button.
// The Mic button runs the DFPlayer: press to start, again for the next song.
// The ADC button selects the line input; repeating it (or pressing it while the
// DFPlayer runs) advances the render routine. Holding a button means nothing extra.
// Audio pins are with their chips: I2SInput.h, Pcm1808.h, Inmp441.h.
#define COMMAND_ACQUISITION_CORE 1
#define COMMAND_SENDER_CORE 0

// USB Serial diagnostics only. Never write text to binary Serial2.
#ifndef COMMAND_AUDIO_DEBUG
#define COMMAND_AUDIO_DEBUG 1
#endif
#ifndef COMMAND_AUDIO_SLOT_DEBUG
#define COMMAND_AUDIO_SLOT_DEBUG 1
#endif

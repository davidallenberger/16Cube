#pragma once
#include <Arduino.h>

// MUST be defined before FastLED is included anywhere
#ifndef FASTLED_ESP32_I2S
#define FASTLED_ESP32_I2S 1   
#endif
#include <FastLED.h>

// Define global cube dimensions
constexpr uint8_t CUBE_SIZE = 16;
constexpr uint8_t CUBE_MAX = CUBE_SIZE - 1; 

// ================== ENVIRONMENT SWITCHES ==================

// Chosen by the PlatformIO env, not by editing this file:
//   esp32dev / wiring / nouart -> HARDWARE_DESKTOP (default when nothing is set)
//   burncube                   -> -DHARDWARE_BURNCUBE (16x16x16 since 2026-12-12)
// 1. HARDWARE WIRING TOPOLOGY
//    HARDWARE_BURNCUBE: QuinLED Dig-Octa Brainboard32-8L, 4 data outputs
//    HARDWARE_DESKTOP:  the original 8-pin serpentine test layout
#if !defined(HARDWARE_BURNCUBE)
#define HARDWARE_DESKTOP
#endif

// 2. RENDER CANVAS
//    Default 16x16x16. TARGET_2026_CUBOID: the earlier 10x10x16 canvas (host
//    tests still run it; the BurnCube line table in CubeCore.cpp is 16^3).
#if defined(HARDWARE_BURNCUBE) && defined(TARGET_2026_CUBOID)
#error "The BurnCube line table is 16x16x16; build burncube without TARGET_2026_CUBOID"
#endif
// (Host tests also run the 10x10x16 canvas alone, with the desktop wiring.)

// The render board has NO Bluetooth radio/task. UARTReceiver owns Core 0;
// animation and all FastLED calls stay on the Arduino Core 1 task.
// =========================================================

#ifdef TARGET_2026_CUBOID
    constexpr uint8_t RNDR_X = 10;
    constexpr uint8_t RNDR_Y = 10;
    constexpr uint8_t RNDR_Z = 16;
    constexpr uint8_t RNDR_PERIMETER = 36; // 10x10 Non-overlapping corners (9+9+9+9)
    constexpr float RNDR_CX = 4.5f;
    constexpr float RNDR_CY = 4.5f;
    constexpr float RNDR_CZ = 7.5f;
#else
    constexpr uint8_t RNDR_X = CUBE_SIZE;
    constexpr uint8_t RNDR_Y = CUBE_SIZE;
    constexpr uint8_t RNDR_Z = CUBE_SIZE;
    constexpr uint8_t RNDR_PERIMETER = 60; // 16x16 Non-overlapping corners (15+15+15+15)
    constexpr float RNDR_CX = (CUBE_SIZE - 1) / 2.0f;
    constexpr float RNDR_CY = (CUBE_SIZE - 1) / 2.0f;
    constexpr float RNDR_CZ = (CUBE_SIZE - 1) / 2.0f;
#endif

// Verify these two pins against the actual render PCB before flashing.
// Desktop retains the supplied pin assignment; BurnCube must be assigned
// explicitly rather than silently starting UART with LED output pins.
// UART is on hold for the BurnCube (2026-12-12): the burncube env builds with
// CUBINA_ENABLE_UART_RECEIVER=0, and pins are required only once it is on.
#if defined(HARDWARE_BURNCUBE) && CUBINA_ENABLE_UART_RECEIVER
#ifndef UART_RX_PIN
#error "Define UART_RX_PIN for the BurnCube UART input (check LED conflicts)"
#endif
#ifndef UART_TX_PIN
#error "Define UART_TX_PIN for BurnCube, or -1 for receive-only"
#endif
#elif !defined(HARDWARE_BURNCUBE)
#ifndef UART_RX_PIN
#define UART_RX_PIN 27
#endif
#ifndef UART_TX_PIN
#define UART_TX_PIN 14
#endif
#endif

// Core Hardware Lifecycle
void initCube();
void showCube();
void clearAll();
void seedAllRng();
void fadeAll(uint8_t fadeAmt);
#if CUBINA_WEB_REMOTE
// Phone remote (render task only): brightness as 0..100 % of the build's
// BRIGHTNESS ceiling, and the current frame's estimated draw.
void applyRemoteBrightnessPercent(uint8_t percent);
void estimateRemotePower(uint8_t &ceiling, uint8_t &set, uint8_t &applied,
                         float &litAmps, float &darkAmps);
#endif
// Slow, endless wiring check; built only in the "wiring" environment
// (CUBINA_WIRING_LOOP=1), where main.cpp runs it instead of the OS.
#if CUBINA_WIRING_LOOP
void runWiringLoopForever();
#endif

// Voxel Read/Write (3D Space -> Physical Space)
void setVoxel(uint8_t x, uint8_t y, uint8_t z, const CRGB& c);
CRGB getVoxel(uint8_t x, uint8_t y, uint8_t z);

// Map perimeter index (0..59) to 2D coordinates (u, w) around the cube faces.
void getPerimeterCoords(uint8_t p, uint8_t& u, uint8_t& w);

// Globally available perimeter-to-3D axis mapping
void setVoxelByAxis(uint8_t u, uint8_t w, uint8_t h, uint8_t axis, CRGB color);

// Debugging
void debugVoxel(uint8_t x, uint8_t y, uint8_t z);
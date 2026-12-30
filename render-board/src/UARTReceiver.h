#pragma once

// Standalone render test: change only this switch, then rebuild/flash render.
// 0: compile out the board-to-board UART2 receiver and return neutral inputs.
//    No receiver task, receive mutex, RX buffer, parser, or UART2 begin/read/write.
// 1: compile the original receiver, unchanged.
// USB Serial logging is separate and remains available in either build.
// The default is deliberately off for this baseline experiment.
#ifndef CUBINA_ENABLE_UART_RECEIVER
#define CUBINA_ENABLE_UART_RECEIVER 0
#endif

#if CUBINA_ENABLE_UART_RECEIVER != 0 && CUBINA_ENABLE_UART_RECEIVER != 1
#error "CUBINA_ENABLE_UART_RECEIVER must be 0 or 1"
#endif

#include <Arduino.h>
#include "GamepadState.h"
#include "SharedProtocol.h"
#include "RenderReport.h"
#include "AudioFrame.h"

// Render-side access to the latest validated command-board data.
// The receiver owns synchronization. Audio reads use the frozen render-frame
// copy; other accessors take their own mutex. Callers never manage a mutex.
// Games can include this header without knowing how the input arrived.
namespace RemoteInputs {
    struct Control {
        bool linked = false;
        bool ready = false;
        bool playbackHeld = false;
        bool stepBack = false; // The latest revision step asked for the previous routine.
        CubinaWire::Mode mode = CubinaWire::Mode::Animation;
        uint32_t session = 0;
        uint32_t revision = 0;
        CubinaWire::InputId input = CubinaWire::InputId::Unknown; // in use, or chosen for later
        CubinaWire::InputId askedInput = CubinaWire::InputId::Unknown; // waiting for the command board
        bool inputMeasured = false; // its sound profile was measured, not assumed
        uint32_t inputRevision = 0; // the demand that only changed the input, as the page asked
    };

    // The only audio entry point for animations. The returned frame has flat
    // Volume/band fields, attack and dedicated-kick flags, and timing helpers.
    // Read as often as needed: this never consumes an event or advances time.
    // Optional sensitivity admits weaker events; it does not rescale volume.
    AudioFrame audio(float sensitivity = 1.0f);

    // Diagnostic view of the same frozen frame, before sensitivity filtering.
    struct AudioAttackDiagnostics {
        bool dedicatedKick;
        uint8_t bassStrength, midStrength, highStrength;
    };
    AudioAttackDiagnostics audioAttackDiagnostics();

    struct Stats {
        uint32_t accepted = 0;
        uint32_t rejected = 0;
        uint32_t duplicates = 0;
    };

    // Initialize storage/UART and start the Core 0 receiver task once.
    void begin();

    Control control();
    Stats stats();

    // This frame's game pad: held buttons plus taps shorter than a frame. Only
    // player one has one, from the /play page; otherwise it is not connected.
    GamepadState gamepad(ControllerRole role);
#if CUBINA_WEB_REMOTE
    // Render task, once per frame: hand over the /play page's pad.
    void setTouchPad(const GamepadState &touch);
#endif

    // What the render board is doing, repeated to the command board over the
    // return wire (RenderReport.h). Does nothing when the receiver is off.
    void setActivity(RenderReport::Activity activity);
    // The owner's page: ask for this sound input until the command board
    // reports it, at most 5 s. Any task.
    void requestInput(CubinaWire::InputId input);

    // Copy a fresh 512-byte occupancy grid into the caller's buffer.
    // Returns false if there is no fresh grid for the current mode.
    bool depth(uint8_t* occupancy512);

    // Called by the animation task's checkpoint, not by individual games.
    // Freezes audio (including its musical clock and event booleans) for the
    // next drawing pass. Clears only pending events,
    // so every read within that frame sees the same results. Returns the
    // matching control snapshot for OS dispatch. No animation calls it.
    Control beginFrame();
}

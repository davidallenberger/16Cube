#pragma once

// The return wire: what the render board says it is doing (RenderReport.h).
// Tetris on the cube starts its music here; a reboot or a lost wire ends it.
// An audio animation picked on the page starts the listening. It goes on after
// that until a mode button is pressed, so coming back to one is instant.
// Acquisition task only; UARTSender owns the other direction.
namespace RenderLink {
    void poll();  // Every loop.
    void print(); // Reply to the serial command "link".
}

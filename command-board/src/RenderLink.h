#pragma once

// The return wire: what the render board says it is doing (RenderReport.h).
// Tetris on the cube starts its music here; a reboot or a lost wire ends it.
// Acquisition task only; UARTSender owns the other direction.
namespace RenderLink {
    void poll();  // Every loop.
    void print(); // Reply to the serial command "link".
}

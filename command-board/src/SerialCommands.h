#pragma once

// Typed commands over USB serial, one per line. Every reply starts with "CAL ",
// which tools/audio_replay/calibrate.py reads.
//
//   ping | link | mode adc|mic|player|anim | player next|volume N | debug on|off
//   get | set gate|corr_hz|agc_ref|kick_min VALUE | measure SECONDS
//   profile | profile use NAME | save | load | defaults | forget
//   pair new|old     strong/weak beats with or without the treble backbeat cues
//   phrase on|off    the beat's place in an 8-beat phrase, or unknown
//   voice on|off     voice level and syllables, or zero
//   drops on|off     section-change count, or 0 (cards never restart on a drop)
namespace SerialCommands {
    void poll(); // Every loop of the acquisition task.
}

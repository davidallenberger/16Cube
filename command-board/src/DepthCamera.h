#pragma once
#include <stdint.h>

// A place for a depth camera; none is connected. Override this weak function in
// a separate .cpp for the chosen camera. Keep the work short and return false
// if there is no new frame.
namespace DepthCamera {
    // One bit per voxel; index x + 16 * (y + 16 * z), bit 0 first, x fastest.
    bool read(uint8_t *occupancy512);
}

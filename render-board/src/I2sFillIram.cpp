// Puts FastLED's I2S refill function (GRB desktop, RGB BurnCube) in IRAM. The patch that makes this
// possible is applied to FastLED by tools/fastled_i2s_iram.py; see the reason
// there (2026-12-02: refill running from flash broke LED output in some
// builds). The build fails if the refill path ends up outside IRAM.
#include "CubeCore.h"

template <> IRAM_ATTR void i2sFillBuffer<GRB>() { i2sFillBufferBody<GRB>(); }
template <> IRAM_ATTR void i2sFillBuffer<RGB>() { i2sFillBufferBody<RGB>(); }

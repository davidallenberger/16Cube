# Render board: keep FastLED's I2S refill path in IRAM (fast RAM).
#
# Why (2026-12-02): every ~30 us the I2S interrupt refills a DMA buffer with
# the next pixel for all 8 lanes. Stock FastLED runs that refill code from
# flash, through a small cache. In some code layouts (any unrelated code
# change could produce one) the refill ran too slowly every time: the LED
# stream came out stretched, so spacers lit and the geometry shifted. With
# the refill code in IRAM the build that always broke ran clean.
#
# What this does:
#   pre-build: patches the downloaded FastLED 3.10.3 (idempotent; re-applied
#     if pio downloads FastLED again). Same driver logic; only where the code
#     lives changes. The GRB copy is placed in IRAM by
#     render-board/src/I2sFillIram.cpp (GCC ignores IRAM_ATTR on templates
#     except on an explicit specialization).
#   post-link: fails the build if the refill path is not in IRAM.

import os
import subprocess

Import("env")  # noqa: F821

MARK = "CUBINA_I2S_IRAM_PATCH"
IRAM_LO, IRAM_HI = 0x40080000, 0x400A0000


def _fail(msg):
    print("\n*** FastLED I2S IRAM patch: " + msg + "\n")
    env.Exit(1)  # noqa: F821


def _edit(path, pairs):
    with open(path) as f:
        s = f.read()
    if MARK in s:
        return False
    for old, new in pairs:
        if s.count(old) != 1:
            _fail("anchor not found in %s (FastLED changed?): %r" % (path, old[:70]))
    for old, new in pairs:
        s = s.replace(old, new)
    s = "// " + MARK + " (applied by tools/fastled_i2s_iram.py)\n" + s
    with open(path, "w") as f:
        f.write(s)
    return True


FILL_BODY = '''// Cubina: the refill path lives in IRAM. GCC ignores section attributes
// on templates, so the body is inlined into an explicit specialization
// (defined IRAM_ATTR in the project's src/I2sFillIram.cpp).
template <EOrder O> __attribute__((always_inline)) inline void i2sFillBufferBody() {
    volatile uint32_t *buf = (uint32_t *)dmaBuffers[gCurBuffer]->buffer;
    gCurBuffer = (gCurBuffer + 1) % NUM_DMA_BUFFERS;
    uint32_t has_data_mask = 0;
    for (int i = 0; i < gI2sNumControllers; ++i) {
        int bit_index = 23 - i;
        PixelController<O> *px = static_cast<PixelController<O> *>(gI2sPixels[i]);
        if (px->has(1)) {
            gPixelRow[0][bit_index] = px->loadAndScale0();
            gPixelRow[1][bit_index] = px->loadAndScale1();
            gPixelRow[2][bit_index] = px->loadAndScale2();
            px->advanceData();
            px->stepDithering();
            has_data_mask |= (1 << (i + 8));
        }
    }
    if (has_data_mask == 0) {
        gDoneFilling = true;
        return;
    }
#if FASTLED_ESP32_I2S_NUM_DMA_BUFFERS > 2
    gCntBuffer++;
#endif
    for (int channel = 0; channel < NUM_COLOR_CHANNELS; ++channel) {
        i2s_transpose_and_encode(channel, has_data_mask, buf);
    }
}
template <EOrder O> void i2sFillBuffer() { i2sFillBufferBody<O>(); }
template <> void i2sFillBuffer<GRB>();

template <int DATA_PIN, int T1, int T2, int T3, EOrder RGB_ORDER = RGB,'''


def patch_fastled():
    root = os.path.join(env.subst("$PROJECT_LIBDEPS_DIR"), env.subst("$PIOENV"),  # noqa: F821
                        "FastLED", "src", "platforms", "esp", "32")
    if not os.path.isdir(root):
        _fail("FastLED not found at " + root + " (run the build again after pio installs it)")
    changed = _edit(os.path.join(root, "i2s", "i2s_esp32dev.cpp"), [
        ("static void transpose8rS32(", "static IRAM_ATTR void transpose8rS32("),
        ("static void transpose32(", "static IRAM_ATTR void transpose32("),
        ("void i2s_transpose_and_encode(", "IRAM_ATTR void i2s_transpose_and_encode("),
        ("bool gDoneFilling = false;",
         "bool gDoneFilling = false;\nvoid *gI2sPixels[32];\nint gI2sNumControllers = 0;"),
    ])
    changed |= _edit(os.path.join(root, "i2s", "i2s_esp32dev.h"), [
        ("extern bool gDoneFilling;",
         "extern bool gDoneFilling;\nextern void *gI2sPixels[32];\nextern int gI2sNumControllers;"),
    ])
    changed |= _edit(os.path.join(root, "clockless_i2s_esp32.h"), [
        ("template <int DATA_PIN, int T1, int T2, int T3, EOrder RGB_ORDER = RGB,", FILL_BODY),
        ("i2s_set_fill_buffer_callback(fillBuffer);",
         "i2s_set_fill_buffer_callback(&i2sFillBuffer<RGB_ORDER>);"),
        ("        int my_index = gNumControllers;\n        ++gNumControllers;\n",
         "        int my_index = gNumControllers;\n        gI2sPixels[my_index] = mPixels;\n"
         "        ++gNumControllers;\n        gI2sNumControllers = gNumControllers;\n"),
        ("    static void fillBuffer() {\n        // -- Alternate between buffers",
         "    static void fillBuffer() { i2sFillBuffer<RGB_ORDER>(); }\n"
         "    static void fillBufferOriginal() {\n        // -- Alternate between buffers"),
    ])
    # BurnCube (2026-12-12) drives RGB order: declare that specialization too,
    # so no build instantiates the flash-resident generic refill. Separate
    # step so FastLED copies patched before this line exists also get it.
    hdr = os.path.join(root, "clockless_i2s_esp32.h")
    with open(hdr) as f:
        h = f.read()
    grb = "template <> void i2sFillBuffer<GRB>();\n"
    rgb = "template <> void i2sFillBuffer<RGB>();\n"
    if rgb not in h:
        if h.count(grb) != 1:
            _fail("GRB specialization line not found in " + hdr)
        with open(hdr, "w") as f:
            f.write(h.replace(grb, grb + rgb))
        changed = True
    print("FastLED I2S IRAM patch: " + ("applied" if changed else "already in place"))


def check_iram(source, target, env):
    elf = str(target[0])
    nm = env.subst("$NM") or "xtensa-esp32-elf-nm"
    out = subprocess.run([nm, "-C", elf], capture_output=True, text=True,
                         env=env["ENV"]).stdout
    need = {"i2sFillBuffer<": None, "i2s_transpose_and_encode(": None,
            "transpose8rS32": None, "interruptHandler(": None}
    for line in out.splitlines():
        parts = line.split(" ", 2)
        if len(parts) < 3:
            continue
        for key in need:
            if key in parts[2]:
                addr = int(parts[0], 16)
                # Keep any copy outside IRAM (e.g. a flash-resident generic
                # refill for an undeclared color order) so it fails the check.
                if need[key] is None or not (IRAM_LO <= addr < IRAM_HI):
                    need[key] = addr
    bad = [k for k, a in need.items() if a is None or not (IRAM_LO <= a < IRAM_HI)]
    if bad:
        # Delete the ELF so a later run relinks and checks again instead of
        # treating the bad image as up to date and uploading it.
        for path in (elf, os.path.splitext(elf)[0] + ".bin"):
            if os.path.exists(path):
                os.remove(path)
        _fail("refill path not in IRAM: " + ", ".join(
            "%s at %s" % (k, "missing" if need[k] is None else hex(need[k])) for k in bad))
    print("FastLED I2S IRAM check: refill path in IRAM (" + ", ".join(
        "%s%s" % (k.rstrip("(<"), "@" + hex(a)) for k, a in need.items()) + ")")


patch_fastled()
env.AddPostAction("$BUILD_DIR/${PROGNAME}.elf", check_iram)  # noqa: F821

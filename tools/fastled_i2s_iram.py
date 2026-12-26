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

#
# Second use (2026-12-26): the same small cache also slowed Clouds from about
# 40 frames a second to 5.6 in one build. The cache holds two pieces of code
# per position; there the noise, mapXYZ and setVoxel shared one, and pushed
# each other out for every light of every frame. So the pieces nearly every
# card shares (HOT below) live in fast RAM too, and the build checks them.
# setVoxel, getVoxel and mapXYZ are marked IRAM_ATTR in CubeCore.cpp.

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


HOT_MARK = "CUBINA_HOT_PATCH"
HOT_HEAD = "// " + HOT_MARK + ''' (applied by tools/fastled_i2s_iram.py)
#ifndef CUBINA_HOT
#if defined(ESP32)
#define CUBINA_HOT __attribute__((section(".iram1.cubina")))
#define CUBINA_HOT_TABLE __attribute__((section(".dram1.cubina")))
#else
#define CUBINA_HOT
#define CUBINA_HOT_TABLE
#endif
#endif
'''


def patch_hot():
    """The 3D noise, its table and the palette lookup: same math, in fast RAM."""
    src = os.path.join(env.subst("$PROJECT_LIBDEPS_DIR"), env.subst("$PIOENV"),  # noqa: F821
                       "FastLED", "src")
    changed = False
    for name, anchors in {
        "noise.cpp": [
            ("FL_PROGMEM static uint8_t const p[] = {", "CUBINA_HOT_TABLE static uint8_t const p[] = {"),
            ("int16_t inoise16_raw(uint32_t x, uint32_t y, uint32_t z)", None),
            ("uint16_t inoise16(uint32_t x, uint32_t y, uint32_t z) {", None),
            ("int8_t inoise8_raw(uint16_t x, uint16_t y, uint16_t z)", None),
            ("uint8_t inoise8(uint16_t x, uint16_t y, uint16_t z) {", None)],
        "lib8tion.h": [("LIB8STATIC int16_t lerp15by16(", None)],
        os.path.join("fl", "colorutils.cpp"): [
            ("CRGB ColorFromPalette(const CRGBPalette16 &pal, fl::u8 index,", None)],
    }.items():
        path = os.path.join(src, name)
        with open(path) as f:
            text = f.read()
        if HOT_MARK in text:
            continue
        for old, new in anchors:
            if text.count("\n" + old) != 1:
                _fail("anchor not found in %s (FastLED changed?): %r" % (path, old))
            text = text.replace("\n" + old, "\n" + (new or "CUBINA_HOT " + old))
        with open(path, "w") as f:
            f.write(HOT_HEAD + text)
        changed = True
    print("Fast drawing code patch: " + ("applied" if changed else "already in place"))


# Copies the compiler builds into their callers are fine; any that stand
# alone must be in fast RAM. The starred ones must exist.
HOT = ("setVoxel(unsigned char, unsigned char, unsigned char, CRGB const&)*",
       "getVoxel(unsigned char, unsigned char, unsigned char)", "mapXYZ(",
       "inoise16_raw(unsigned int, unsigned int, unsigned int)",
       "inoise16(unsigned int, unsigned int, unsigned int)*",
       "inoise8_raw(unsigned short, unsigned short, unsigned short)",
       "inoise8(unsigned short, unsigned short, unsigned short)*", "lerp15by16(",
       "fl::ColorFromPalette(fl::CRGBPalette16 const&, unsigned char, unsigned char, fl::TBlendType)*",
       "noise_detail::p*")


def hot_problems(nm_lines):
    """nm_lines: (address, name) of every symbol. What is missing or in flash."""
    bad = []
    for want in HOT:
        name = want.rstrip("*")
        at = [a for a, n in nm_lines if (n.startswith(name) if name.endswith("(") else n == name)]
        if want.endswith("*") and not at:
            bad.append(name + " missing")
        bad += ["%s at %s" % (name, hex(a)) for a in at
                if not (IRAM_LO <= a < IRAM_HI or 0x3FFB0000 <= a < 0x40000000)]
    return bad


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
    symbols = [line.split(" ", 2) for line in out.splitlines()]
    hot = hot_problems([(int(q[0], 16), q[2]) for q in symbols if len(q) == 3 and q[0]])
    if bad or hot:
        # Delete the ELF so a later run relinks and checks again instead of
        # treating the bad image as up to date and uploading it.
        for path in (elf, os.path.splitext(elf)[0] + ".bin"):
            if os.path.exists(path):
                os.remove(path)
        if hot:
            _fail("drawing code not in fast RAM: " + ", ".join(hot))
        _fail("refill path not in IRAM: " + ", ".join(
            "%s at %s" % (k, "missing" if need[k] is None else hex(need[k])) for k in bad))
    print("FastLED I2S IRAM check: refill path in IRAM (" + ", ".join(
        "%s%s" % (k.rstrip("(<"), "@" + hex(a)) for k, a in need.items()) + "); drawing code in fast RAM")


patch_fastled()
patch_hot()
env.AddPostAction("$BUILD_DIR/${PROGNAME}.elf", check_iram)  # noqa: F821

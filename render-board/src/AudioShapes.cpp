#include "Audio.h"
#include "GeometryEngine.h"
#include "Shapes.h"

namespace {
    constexpr uint32_t cubeColorPeriodMs = 6000;
    constexpr uint32_t cubeColorFadeMs = 600;
    constexpr uint32_t rainbowColors[] = {
        0xFF0000, 0xFF8000, 0xFFFF00, 0x00FF00, 0x0000FF, 0x4B0082, 0x9400D3
    };
    constexpr uint8_t rainbowColorCount = sizeof(rainbowColors) / sizeof(rainbowColors[0]);

    uint8_t nextRainbowColor(uint8_t previous) {
        return (previous + random8(1, rainbowColorCount)) % rainbowColorCount;
    }

    // The shape renderer integrates the rate and preserves orientation as
    // BPM moves. Keep the idle and 120 BPM anchors and open up the fast end.
    float shapeRateForBpm(float bpm) {
        if (bpm < 80.0f) return 0.1f + 0.6f * constrain((bpm - 12.0f) / 68.0f, 0.0f, 1.0f);
        if (bpm < 120.0f) return 1.0f + (bpm - 120.0f) * 0.0075f;
        return min(3.0f, 1.0f + (bpm - 120.0f) * 0.05f);
    }

    // Center-shape color: one complementary pair (a hue and its opposite),
    // stepping a fixed distance around the color wheel on each accepted hit
    // so successive pairs contrast without looking random.
    constexpr uint8_t shapeHueStep = 80;
    CRGB shapeHue(uint8_t hue) { return CRGB(CHSV(hue, 255, 255)); }

    const char *const rainbowColorNames[] = {"Red", "Orange", "Yellow", "Green", "Blue", "Indigo", "Violet"};

    // Shape colors are the card's main color story: log the pair on entry
    // and on every kick-driven change (object 1 = shape).
    void logShapeHue(const char *effect, uint8_t hue, const char *second) {
        char scheme[96];
        snprintf(scheme, sizeof(scheme), "Hue %u %s / %s %s", unsigned(hue), PaletteUtils::getHueName(hue), second,
                 PaletteUtils::getHueName(uint8_t(hue + 128)));
        PaletteUtils::logColor(effect, scheme, 1);
    }

    // Beat clock position as whole beats and fraction, from the public
    // beatAngle (wraps every 960 beats; callers count differences mod 960).
    constexpr uint16_t beatWrap = 960;
    void beatPosition(const RemoteInputs::AudioFrame &audio, uint32_t &whole, float &fraction) {
        const float position = audio.beatAngle(beatWrap) / 6.283185307f * float(beatWrap);
        whole = min(uint32_t(beatWrap - 1), uint32_t(position));
        fraction = fminf(1.0f, fmaxf(0.0f, position - float(whole)));
    }

    // Color changes once every 8 beats on the shared beat clock (owner,
    // 2026-12-01; was the first bass kick after 4 beats).
    struct ShapeColorClock {
        uint32_t eighth = 0;
        bool started = false;
        bool admit(const RemoteInputs::AudioFrame &audio) {
            uint32_t whole;
            float fraction;
            beatPosition(audio, whole, fraction);
            const uint32_t now = whole / 8; // 960 is a multiple of 8.
            const bool change = started && now != eighth;
            eighth = now;
            started = true;
            return change;
        }
    };


    void setOctahedronColors(TextureState &texture, uint8_t hue) {
        texture.palette = PaletteUtils::getDynamicContrastPalette(CRGB::Gray);
        texture.palette[1] = shapeHue(hue);
        texture.palette[2] = shapeHue(uint8_t(hue + 128));
        texture.palette[3] = shapeHue(uint8_t(hue + 64));
    }
}

struct Audio::VolumeCubes {
    const int maxEdge;
    uint8_t targetColor = random8(rainbowColorCount);
    uint8_t previousColor = targetColor;
    uint32_t colorStartedMs = millis();
    CRGB color{rainbowColors[targetColor]};
    float visibleVolume = 0.0f;
    float edge = 0.0f;

    explicit VolumeCubes(int maxEdge) : maxEdge(maxEdge) { logCubes(); }

    // Corner cubes (object 2) change rainbow color every 6 s.
    void logCubes() const {
        char scheme[48];
        snprintf(scheme, sizeof(scheme), "Corner cubes %s", rainbowColorNames[targetColor]);
        PaletteUtils::logColor("Audio Shapes", scheme, 2);
    }

    void update(uint8_t volume, uint32_t deltaMs) {
        const int fullVolume = max(1, int(controls().shapeVolumeForFullCube));
        const float retained = expf(-float(deltaMs) / cubeSizeReleaseMs);
        visibleVolume = trackShapeSize(visibleVolume, min(int(volume), fullVolume), retained);
        edge = maxEdge * cbrtf(visibleVolume / fullVolume);

        const uint32_t now = millis();
        const uint32_t age = now - colorStartedMs;
        if (age >= cubeColorPeriodMs) {
            previousColor = targetColor;
            targetColor = nextRainbowColor(targetColor);
            colorStartedMs += age - age % cubeColorPeriodMs;
            logCubes();
        }
        const float progress = min(1.0f, float(now - colorStartedMs) / cubeColorFadeMs);
        const float eased = progress * progress * (3.0f - 2.0f * progress);
        color = blend(CRGB(rainbowColors[previousColor]), CRGB(rainbowColors[targetColor]),
                      uint8_t(255.0f * eased));
    }

    void draw() const {
        if (edge <= 0.0f) return;
        // Grow from the innermost voxel of each corner block toward its three outer faces.
        const int inner = maxEdge - 1;
        for (unsigned corner = 0; corner < 8; ++corner) {
            const bool lowX = !(corner & 1), lowY = !(corner & 2), lowZ = !(corner & 4);
            GeometryEngine::drawCornerCube(lowX ? inner : RNDR_X - maxEdge,
                                           lowY ? inner : RNDR_Y - maxEdge,
                                           lowZ ? inner : RNDR_Z - maxEdge,
                                           lowX, lowY, lowZ, edge, color);
        }
    }
};

struct Audio::CylinderResponse {
    VolumeCubes cubes{3};
    TextureState caps{MODE_SOLID};
    uint8_t hue = random8();
    ShapeColorClock colorClock;
    uint32_t kicks = 0;
    uint32_t changes = 0;

    static float update(TextureState &texture, uint32_t deltaMs, void *context) {
        auto &response = *static_cast<CylinderResponse *>(context);
        if (!texture.cylinderCaps) {
            texture.cylinderCaps = &response.caps;
            texture.palette[0] = shapeHue(response.hue);
            response.caps.palette[0] = shapeHue(uint8_t(response.hue + 128));
            logShapeHue("Audio Shapes Cylinder", response.hue, "caps");
        }

        const auto audio = RemoteInputs::audio();
        if (audio.dedicatedBassKick) ++response.kicks;
        if (response.colorClock.admit(audio)) {
            ++response.changes;
            response.hue += shapeHueStep;
            texture.palette[0] = shapeHue(response.hue);
            response.caps.palette[0] = shapeHue(uint8_t(response.hue + 128));
            logShapeHue("Audio Shapes Cylinder", response.hue, "caps");
        }
        response.cubes.update(audio.volumeSm, deltaMs);

        const float rate = shapeRateForBpm(audio.bpm);
        char detail[128];
        snprintf(detail, sizeof(detail),
                 "Cylinder rate=%.2fx kicks=%lu changes=%lu hue=%u cubeEdge=%.2f",
                 double(rate), (unsigned long)response.kicks, (unsigned long)response.changes,
                 unsigned(response.hue), double(response.cubes.edge));
        debug(audio, detail, audio.dedicatedBassKick ? response.kicks : 0);
        return rate;
    }

    static void drawCubes(void *context) {
        static_cast<const CylinderResponse *>(context)->cubes.draw();
    }
};

struct Audio::OctahedronResponse {
    VolumeCubes cubes{4};
    uint8_t hue = random8();
    bool colored = false;
    ShapeColorClock colorClock;
    uint32_t kicks = 0;
    uint32_t changes = 0;

    static float update(TextureState &texture, uint32_t deltaMs, void *context) {
        auto &response = *static_cast<OctahedronResponse *>(context);
        if (!response.colored) {
            setOctahedronColors(texture, response.hue);
            logShapeHue("Audio Shapes Octahedron", response.hue, "faces");
            response.colored = true;
        }
        const auto audio = RemoteInputs::audio();
        if (audio.dedicatedBassKick) ++response.kicks;
        if (response.colorClock.admit(audio)) {
            ++response.changes;
            response.hue += shapeHueStep;
            setOctahedronColors(texture, response.hue);
            logShapeHue("Audio Shapes Octahedron", response.hue, "faces");
        }
        response.cubes.update(audio.volumeSm, deltaMs);

        const float rate = shapeRateForBpm(audio.bpm);
        char detail[128];
        snprintf(detail, sizeof(detail), "Octahedron rate=%.2fx cubeEdge=%.2f fullVol=%d kicks=%lu changes=%lu",
                 double(rate), double(response.cubes.edge), max(1, int(controls().shapeVolumeForFullCube)),
                 (unsigned long)response.kicks, (unsigned long)response.changes);
        debug(audio, detail, audio.dedicatedBassKick ? response.kicks : 0);
        return rate;
    }

    static void drawCubes(void *context) {
        static_cast<const OctahedronResponse *>(context)->cubes.draw();
    }
};

void Audio::animateCylinder() {
    CylinderResponse response;
    const Shapes::FrameControl control{CylinderResponse::update, TestDemo::audioRoutineRunning, &response,
                                       CylinderResponse::drawCubes};
    // The frame callback sets both materials before the first draw.
    Shapes::animateTumbling(SHAPE_CYLINDER, 0, RENDER_SOLID, CRGBPalette16(CRGB(CRGB::Black)),
                            MODE_SOLID, 1.0f, true, &control);
}

void Audio::animateOctahedron() {
    OctahedronResponse response;
    const Shapes::FrameControl control{OctahedronResponse::update, TestDemo::audioRoutineRunning, &response,
                                       OctahedronResponse::drawCubes};
    // Gray selects the geometry engine's existing contrasting material split.
    Shapes::animateSpinning(SHAPE_OCTAHEDRON, 0, 1.1f, RENDER_SOLID, CRGBPalette16(CRGB(CRGB::Gray)),
                            MODE_SOLID, true, &control);
}

#pragma once
#include "CubeCore.h"
#include "Easing.h"

#include "CuratedPalettes.h"

// ==========================================
// V2 architecture (the brushes)
// ==========================================
enum ShaderMode {
    MODE_SOLID,           // Explicitly ignores time and space
    MODE_UNIFORM_CYCLE,   // Solid color, shifts over time - moving texture
    MODE_SPATIAL_GRADIENT,// Frozen 3D heatmap 
    MODE_LINEAR_FLOW,     // 3D waves of color - moving texture it cycles whatever is spread across the field
    MODE_NOISE_FIELD,     // 3D Perlin Clouds (Blends)
    MODE_SCATTER,         // Digital Hash Glitter (Random)
    MODE_DISTANCE_FIELD,  // 3D Lava Lamp Cores (Metaballs) - moving texture
    MODE_HIPHOTIC,         // Self-contained generative math - moving texture: Use Hiphotic when you want a smooth, highly structured, full-color mathematical gradient washing across a shape. 
    MODE_DISTORTION_WAVES, // 3D Euclidean interference patterns
    MODE_SOAP,
    MODE_WAVING_CELL,
    SHADER_MODE_COUNT
};

namespace TextureDetail {
    // The eye's radial flame is a material tied to its front-facing disk.
    // Cache the coordinates shared by each strand through the sphere.
    struct RadialFireColumn {
        uint16_t flameX, flameZ;
        int phase, rimHeat;

        RadialFireColumn(int x, int z, float u, float v, uint16_t time) {
            const float radius = sqrtf(u * u + v * v);
            const uint8_t roll = inoise8(x * 64, z * 64, time);
            const float radialScale = 1.0f / max(0.36f, radius);
            flameX = uint16_t(4096 + u * radialScale * 420 + roll);
            flameZ = uint16_t(4096 + v * radialScale * 420 - roll);
            phase = int(radius * 490) - int(time);
            rimHeat = int(42.0f * constrain((radius - 0.55f) / 0.35f, 0.0f, 1.0f));
        }

        CRGB colorAt(int y, const CRGBPalette16 &palette) const {
            const uint8_t flame = inoise8(flameX, flameZ, uint16_t(phase + y * 42));
            const int heat = constrain(int(flame) + rimHeat - 20, 55, 218);
            CRGB color = ColorFromPalette(palette, heat, 255, LINEARBLEND_NOWRAP);
            color.b = 0;
            return color;
        }
    };

    inline uint8_t soapNoise(uint32_t seed, uint32_t phase, int32_t x, int32_t y, int32_t z) {
        return inoise16(seed + phase + uint32_t(x), seed + 0x2356B1u + phase + uint32_t(y),
                        seed + 0x61798Du + phase + uint32_t(z)) >> 8;
    }

    inline uint8_t soapPalettePosition(uint8_t noise) {
        return uint8_t(3 * (255 - noise));
    }

    // The last three of Soap's four noises repeat: the first depends on x and y
    // only, and the next two vary smoothly on a flat sheet. So on a big surface
    // they are worked out once, on a grid, and read from there (Box with Soap
    // took 51 ms a frame). Only the last noise is per light. Small objects,
    // each on its own clock, never fill enough of it to pay: the first 512
    // lights in a row on one clock use the plain way.
    struct SoapSheets {
        static constexpr int shift = 13, step = 1 << shift;    // 1/8 of a noise cell.
        static constexpr int below = 10, cells = 41;           // From -81,920 to +245,760.
        static constexpr unsigned plainLights = 512;
        uint32_t phase = 0;
        unsigned lights = 0;
        bool ready = false;
        uint16_t first[RNDR_X][RNDR_Y], second[RNDR_X][cells], third[cells][cells];

        // Whether to use the sheets for this light. Render task only.
        bool use(uint32_t now) {
            if (now != phase || !lights) {
                phase = now;
                lights = 0;
                ready = false;
            }
            if (lights < plainLights) {
                ++lights;
                return false;
            }
            if (!ready) {
                memset(first, 0, sizeof(first));
                memset(second, 0, sizeof(second));
                memset(third, 0, sizeof(third));
                ready = true;
            }
            return true;
        }
    };
    inline SoapSheets &soapSheets() {
        static SoapSheets sheets;
        return sheets;
    }

    // Sample the displaced dye field directly so independently timed brushes
    // can coexist without the standalone Soap animation's history buffer.
    // Inspired by WLED's Soap (Stepko, blazoncek).
    inline uint8_t soapIndex(uint8_t x, uint8_t y, uint8_t z, uint32_t phase) {
        constexpr uint32_t seed = 0x268000u;
        constexpr int32_t displacement = 600;
        int32_t sx = x * (160000 / RNDR_X);
        int32_t sy = y * (160000 / RNDR_Y);
        int32_t sz = z * (160000 / RNDR_Z);
        SoapSheets &sheets = soapSheets();
        if (sheets.use(phase)) {
            const auto noise = [&](int32_t nx, int32_t ny, int32_t nz) {
                return inoise16(seed + phase + uint32_t(nx), seed + 0x2356B1u + phase + uint32_t(ny),
                                seed + 0x61798Du + phase + uint32_t(nz));
            };
            constexpr int32_t base = SoapSheets::below * SoapSheets::step;
            // Each grid value is worked out the first time it is needed; 0 = not yet.
            uint16_t &flat = sheets.first[x][y];
            if (!flat) flat = noise(sx, sy, 0);
            sz += (int32_t(flat >> 8) - 128) * displacement;
            const int zc = (sz + base) >> SoapSheets::shift;
            const int32_t zf = (sz + base) & (SoapSheets::step - 1);
            const auto second = [&](int c) -> int32_t {
                uint16_t &v = sheets.second[x][c];
                if (!v) v = noise(sx, 0, c * SoapSheets::step - base);
                return v;
            };
            const int32_t a = second(zc), b = second(zc + 1);
            sy += (((a + (((b - a) * zf) >> SoapSheets::shift)) >> 8) - 128) * displacement;
            const int yc = (sy + base) >> SoapSheets::shift;
            const int32_t yf = (sy + base) & (SoapSheets::step - 1);
            const auto third = [&](int cy, int cz) -> int32_t {
                uint16_t &v = sheets.third[cy][cz];
                if (!v) v = noise(0, cy * SoapSheets::step - base, cz * SoapSheets::step - base);
                return v;
            };
            const int32_t p = third(yc, zc), q = third(yc, zc + 1), r = third(yc + 1, zc), s = third(yc + 1, zc + 1);
            const int32_t low = p + (((q - p) * zf) >> SoapSheets::shift),
                          high = r + (((s - r) * zf) >> SoapSheets::shift);
            sx += (((low + (((high - low) * yf) >> SoapSheets::shift)) >> 8) - 128) * displacement;
            return soapPalettePosition(soapNoise(seed, phase, sx, sy, sz));
        }
        // Trace backwards through the three axis shifts, sampling each lane
        // at its edge as in the history-based version.
        sz += (int32_t(soapNoise(seed, phase, sx, sy, 0)) - 128) * displacement;
        sy += (int32_t(soapNoise(seed, phase, sx, 0, sz)) - 128) * displacement;
        sx += (int32_t(soapNoise(seed, phase, 0, sy, sz)) - 128) * displacement;
        return soapPalettePosition(soapNoise(seed, phase, sx, sy, sz));
    }

    // Inspired by WLED's Waving Cell (Stepko, blazoncek).
    // calmDepth divides how much the pattern shifts from front to back.
    inline uint8_t wavingCellIndex(uint8_t x, uint8_t y, uint8_t z, float elapsedMs, int calmDepth = 1) {
#ifdef HARDWARE_BURNCUBE
        const int column = y, depth = x;
        constexpr int depthSize = RNDR_X;
#else
        const int column = x, depth = y;
        constexpr int depthSize = RNDR_Y;
#endif
        const int row = RNDR_Z - 1 - z;
        const uint32_t time = uint32_t(elapsedMs * (129.0f / 32.0f));
        const uint8_t depthTime = uint32_t(elapsedMs / 19.0f);
        const int depthPhase = 220 * depth / (depthSize - 1);
        const int depthWave = (int(sin8(uint8_t(depthPhase + depthTime))) - int(sin8(depthTime))) / (2 * calmDepth);
        const int anchorShift = (int(cos8(uint8_t(depthPhase))) - 255) / (8 * calmDepth);
        const uint8_t bend = sin8(uint8_t((((uint32_t(row) << 8) + time) * 9) >> 8));
        const uint8_t anchor = cos8(uint8_t(row * 17 + anchorShift));
        const uint8_t wave = sin8(uint8_t(column * 17 + bend + depthWave));
        return uint8_t(wave + anchor + (time >> 8));
    }
}

// ==========================================
// Unified palette utilities
// ==========================================
// Add this simple struct right above or inside PaletteUtils
struct PaletteDescription {
    const char *name = "Unspecified";
    int16_t id = -1;
    CRGB solidColor = CRGB::Black;
    bool isSolid = false;
};

struct TexturePlan { 
    ShaderMode sMode; 
    CRGBPalette16 palette;
    PaletteDescription color;
};
#ifndef CUBINA_LOG_ANIMATION_COLORS
#define CUBINA_LOG_ANIMATION_COLORS 0
#endif
#if CUBINA_WEB_REMOTE
namespace TestDemo {
    // The phone page shows the same choices the log prints (TestDemo.cpp).
    void remoteLogged(const char *effect, ShaderMode shader, const PaletteDescription &color, unsigned object);
}
#endif

class PaletteUtils {
public:
    // A color at full value: scaled so its brightest channel is 255, hue
    // and saturation kept; black stays black. The one place for this
    // (rule 19: new cards lift palette colors to peak 255).
    static CRGB fullValue(CRGB color) {
        const uint8_t peak = max(color.r, max(color.g, color.b));
        if (!peak) return color;
        return CRGB(uint8_t(unsigned(color.r) * 255 / peak), uint8_t(unsigned(color.g) * 255 / peak),
                    uint8_t(unsigned(color.b) * 255 / peak));
    }

    static PaletteDescription &lastPaletteDescription() {
        static PaletteDescription description;
        return description;
    }

    static void describePalette(const char *name, int16_t id = -1) {
        auto &description = lastPaletteDescription();
        description.name = name;
        description.id = id;
        description.isSolid = false;
        snprintf(getPaletteNameBuffer(), 64, "%s", name);
    }

    static void describeSolid(CRGB color) {
        auto &description = lastPaletteDescription();
        description.name = "Solid";
        description.id = -1;
        description.solidColor = color;
        description.isSolid = true;
        snprintf(getPaletteNameBuffer(), 64, "Solid #%02X%02X%02X", color.r, color.g, color.b);
    }

    static const char *shaderName(ShaderMode mode) {
        static const char *names[] = {"Solid", "Uniform Cycle", "Spatial Gradient", "Linear Flow",
            "Noise Field", "Scatter", "Distance Field", "Hiphotic", "Distortion Waves", "Soap", "Waving Cell"};
        static_assert(sizeof(names) / sizeof(names[0]) == SHADER_MODE_COUNT, "Every shader needs a name");
        return names[mode];
    }

    static void logColor(const char *effect, const char *scheme, unsigned object = 0) {
#if CUBINA_LOG_ANIMATION_COLORS
        Serial.printf("Colors | %s | object %u | %s\n", effect, object, scheme);
#endif
    }

    static void logTexture(const char *effect, ShaderMode shader,
                           const PaletteDescription &color, unsigned object = 0) {
#if CUBINA_WEB_REMOTE
        TestDemo::remoteLogged(effect, shader, color, object);
#endif
#if CUBINA_LOG_ANIMATION_COLORS
        Serial.printf("Colors | %s | object %u | %s | ", effect, object, shaderName(shader));
        if (shader == MODE_HIPHOTIC) Serial.println("Native HSV");
        else if (color.isSolid) {
            Serial.printf("Solid #%02X%02X%02X\n", color.solidColor.r, color.solidColor.g, color.solidColor.b);
        } else if (color.id >= 0) {
            Serial.printf("ID %02d %s\n", color.id, color.name);
        } else {
            Serial.println(color.name);
        }
#endif
    }

    static void logTexture(const char *effect, const TexturePlan &plan, unsigned object = 0) {
        logTexture(effect, plan.sMode, plan.color, object);
    }

    // Effects that sample a palette directly (no shader): name the palette
    // the last getRandomPalette()/describePalette() call chose.
    static void logPalette(const char *effect, unsigned object = 0) {
#if CUBINA_LOG_ANIMATION_COLORS
        const auto &color = lastPaletteDescription();
        Serial.printf("Colors | %s | object %u | Palette only | ", effect, object);
        if (color.isSolid) {
            Serial.printf("Solid #%02X%02X%02X\n", color.solidColor.r, color.solidColor.g, color.solidColor.b);
        } else if (color.id >= 0) {
            Serial.printf("ID %02d %s\n", color.id, color.name);
        } else {
            Serial.println(color.name);
        }
#endif
    }

    // Per-shader palette block lists (marks in
    // docs/PALETTE_REVIEW.md), in addition to the dark list. The busier the
    // shader, the more palettes lose legibility, so each list contains the
    // one before it: Distance Field = Noise Field, then Distortion Waves,
    // then Soap. Scatter has its own list (from the BurnCube:
    // palettes whose dark entries it sprinkles through the cube as dark
    // lights). Linear Flow and the other shaders block nothing. A blocked
    // palette is never picked at random for that shader, dark permission or
    // not; code that loads a palette directly is not affected.
    static bool paletteBlockedFor(ShaderMode shader, int16_t id) {
        static const uint8_t distanceOrNoise[] = {10, 12, 38, 45, 46, 47, 49, 50, 59, 66, 67};
        static const uint8_t distortion[] = {9, 10, 12, 17, 38, 39, 45, 46, 47, 48, 49, 50, 59, 66, 67};
        static const uint8_t soap[] = {9, 10, 12, 17, 28, 29, 32, 38, 39, 40, 42, 44, 45, 46, 47, 48, 49,
                                       50, 51, 52, 55, 59, 61, 66, 67, 69};
        static const uint8_t scatter[] = {12, 39, 46}; // Rainbow Bands, Autumn, April Night.
        const uint8_t *list = nullptr;
        size_t count = 0;
        switch (shader) {
            case MODE_DISTANCE_FIELD:
            case MODE_NOISE_FIELD:
                list = distanceOrNoise;
                count = sizeof(distanceOrNoise);
                break;
            case MODE_DISTORTION_WAVES:
                list = distortion;
                count = sizeof(distortion);
                break;
            case MODE_SOAP:
                list = soap;
                count = sizeof(soap);
                break;
            case MODE_SCATTER:
                list = scatter;
                count = sizeof(scatter);
                break;
            default: return false;
        }
        for (size_t i = 0; i < count; ++i)
            if (list[i] == id) return true;
        return false;
    }

#if INCLUDE_CURATED_PALETTES
    // Equal chances across the eligible catalog entries: not dark (unless
    // allowed) and not blocked for `shader` (MODE_LINEAR_FLOW blocks none).
    static CRGBPalette16 selectCuratedPalette(bool allowDark, ShaderMode shader = MODE_LINEAR_FLOW) {
        const auto eligible = [&](const CuratedPalettes::Entry &entry) {
            return (allowDark || !entry.isDarkPalette) && !paletteBlockedFor(shader, entry.id);
        };
        size_t pool = 0;
        for (const auto &entry : CuratedPalettes::entries) pool += eligible(entry) ? 1 : 0;
        size_t choice = random8(uint8_t(pool));
        const CuratedPalettes::Entry *picked = &CuratedPalettes::entries[0];
        for (const auto &entry : CuratedPalettes::entries) {
            if (!eligible(entry)) continue;
            if (choice-- == 0) {
                picked = &entry;
                break;
            }
        }
        if (picked->id < 12) snprintf(getPaletteNameBuffer(), 64, "%s", picked->name);
        else snprintf(getPaletteNameBuffer(), 64, "%s (ID %u)", picked->name, unsigned(picked->id));
        auto &description = lastPaletteDescription();
        description.name = picked->name;
        description.id = picked->id;
        description.isSolid = false;
        return CuratedPalettes::load(*picked);
    }
#endif

    static CRGBPalette16 firePalette() {
        // The Fire palette from WLED's PS Fire (DedeHai); see CuratedPalettes.cpp
        // for the palette notice.
        static const uint8_t fireGradient[] PROGMEM = {
            0, 0, 0, 0, 46, 77, 0, 0, 96, 177, 0, 0, 108, 196, 38, 9,
            119, 215, 76, 19, 146, 235, 115, 29, 174, 255, 153, 41,
            188, 255, 178, 41, 202, 255, 204, 41, 218, 255, 230, 41,
            234, 255, 255, 41, 244, 255, 255, 143, 255, 255, 255, 255
        };
        return CRGBPalette16(fireGradient);
    }

    // Header-safe static buffer for debugging
    static char* getPaletteNameBuffer() {
        static char buffer[64] = "Unknown";
        return buffer;
    }

    // Translates 8-bit FastLED math into plain English
    static const char* getHueName(uint8_t hue) {
        if (hue < 11) return "Red";
        if (hue < 32) return "Orange";
        if (hue < 54) return "Yellow";
        if (hue < 85) return "Green";
        if (hue < 128) return "Aqua/Cyan";
        if (hue < 170) return "Blue";
        if (hue < 213) return "Purple";
        if (hue < 245) return "Pink/Magenta";
        return "Red";
    }

    // `shader`: the shader that will draw the palette, for its block list.
    static CRGBPalette16 getRandomOrganicPalette(bool allowDark = false, ShaderMode shader = MODE_LINEAR_FLOW) {
#if INCLUDE_CURATED_PALETTES
        return selectCuratedPalette(allowDark, shader);
#else
        return getRandomClassicOrganicPalette();
#endif
    }

    static CRGBPalette16 getRandomClassicOrganicPalette() {
        uint8_t p = random8(4);
        if (p == 0) {
            describePalette("Ocean (Blues/Greens)", 9);
            return OceanColors_p;
        } else if (p == 1) {
            describePalette("Lava (Reds/Oranges)", 8);
            return LavaColors_p;
        } else if (p == 2) {
            describePalette("Forest (Greens/Yellows)", 10);
            return ForestColors_p;
        } else {
            describePalette("Party (Neon Mix)", 6);
            return PartyColors_p;
        }
    }

    static CRGBPalette16 getRandomPalette(bool allowDark = false, ShaderMode shader = MODE_LINEAR_FLOW) {
#if INCLUDE_CURATED_PALETTES
        return selectCuratedPalette(allowDark, shader);
#else
        if (random8(5) == 0) {
            describePalette("Rainbow", 11);
            return RainbowColors_p;
        }
        return getRandomOrganicPalette();
#endif
    }

    static CRGB getRandomVibrantColor() {
        // Force max saturation and value to guarantee a bright, pretty neon color
        uint8_t hue = random8();
        const CRGB color = CHSV(hue, 255, 255);
        describeSolid(color);
        return color;
    }

    static CRGBPalette16 getSmartPalette(ShaderMode sMode, bool useFullPool = false, bool allowDark = false) {
        if (sMode == MODE_SOAP) {
            return getRandomPalette(allowDark, sMode);
        }
        if (sMode == MODE_WAVING_CELL) {
            if (random8(2)) {
                describePalette("Party (Neon Mix)", 6);
                return PartyColors_p;
            }
            describePalette("Rainbow", 11);
            return RainbowColors_p;
        }
        if (sMode == MODE_SOLID || (sMode == MODE_SPATIAL_GRADIENT && !useFullPool)) {
            return CRGBPalette16(getRandomVibrantColor());
        }
        if (useFullPool && sMode != MODE_HIPHOTIC) {
            return getRandomPalette(allowDark, sMode);
        }
        if (useFullPool) {
            describePalette("Hiphotic Native", -1);
            return PartyColors_p;
        }
        if (sMode == MODE_NOISE_FIELD || sMode == MODE_LINEAR_FLOW || sMode == MODE_DISTANCE_FIELD || sMode == MODE_DISTORTION_WAVES) {
            return getRandomOrganicPalette(allowDark, sMode);
        }
        describePalette("Party (Neon Mix)", 6);
        return PartyColors_p; 
    }
   
    static ShaderMode getRandomNonSolidShader() {
        return ShaderMode(random8(MODE_UNIFORM_CYCLE, SHADER_MODE_COUNT));
    }

   static TexturePlan getRandomNonSolidTexturePlan(bool useFullPool = false, bool allowDark = false) {
        TexturePlan plan;
        plan.sMode = getRandomNonSolidShader();

        if (useFullPool) {
            plan.palette = getSmartPalette(plan.sMode, true, allowDark);
            plan.color = lastPaletteDescription();
            return plan;
        }
        
        switch (plan.sMode) {
            case MODE_UNIFORM_CYCLE:
                describePalette("Rainbow", 11);
                plan.palette = RainbowColors_p; 
                break;
            case MODE_SPATIAL_GRADIENT:
            case MODE_LINEAR_FLOW:
            case MODE_NOISE_FIELD:
            case MODE_SCATTER:
            case MODE_DISTORTION_WAVES:
                plan.palette = PaletteUtils::getRandomOrganicPalette(allowDark, plan.sMode);
                break;
            case MODE_HIPHOTIC:
                describePalette("Hiphotic Native", -1);
                plan.palette = PartyColors_p;
                break;
            default:
                plan.palette = getSmartPalette(plan.sMode, false, allowDark);
                break;
        }
        plan.color = lastPaletteDescription();
        return plan;
    }

    // Moving, spatially varied paints for volume-driven shapes. Every
    // mode uses its own palette policy or the general moving texture palettes.
    // Hiphotic generates its own hues. Solid, uniform cycle and scatter are
    // deliberately outside this pool so the shape retains spatial color detail.
    static TexturePlan getRandomMovingTexturePlan() {
        const ShaderMode modes[] = {MODE_LINEAR_FLOW, MODE_NOISE_FIELD,
            MODE_DISTANCE_FIELD, MODE_HIPHOTIC, MODE_DISTORTION_WAVES, MODE_SOAP, MODE_WAVING_CELL};
        TexturePlan plan;
        plan.sMode = modes[random8(sizeof(modes) / sizeof(modes[0]))];
        plan.palette = plan.sMode == MODE_SOAP || plan.sMode == MODE_WAVING_CELL
            ? getSmartPalette(plan.sMode) : getRandomPalette(false, plan.sMode);
        if (plan.sMode == MODE_HIPHOTIC) {
            describePalette("Hiphotic Native", -1);
        }
        plan.color = lastPaletteDescription();
        return plan;
    }

    static TexturePlan getRandomTexturePlan(bool useFullPool = false, bool allowDark = false) {
        // 33% Chance for a Solid Color
        if (random8(100) < 33) {
            TexturePlan plan;
            plan.sMode = MODE_SOLID; 
            plan.palette = CRGBPalette16(getRandomVibrantColor());
            plan.color = lastPaletteDescription();
            return plan;
        } 
        
        // 67% Chance to just route directly into the flattened non-solid pool
        return getRandomNonSolidTexturePlan(useFullPool, allowDark);
    }

    // Geometry-led effects: same solid weighting as the general picker, but
    // only a stationary gradient otherwise. Shared pool and dark policy apply.
    static TexturePlan getRandomStaticTexturePlan(bool useFullPool = true, bool allowDark = false) {
        TexturePlan plan;
        plan.sMode = random8(100) < 33 ? MODE_SOLID : MODE_SPATIAL_GRADIENT;
        plan.palette = getSmartPalette(plan.sMode, useFullPool, allowDark);
        plan.color = lastPaletteDescription();
        return plan;
    }

    // Merkaba's approved component colors. Callers choose the four-color
    // symmetry scheme or a curated two-component split; arbitrary textures
    // must not hide its interlocking geometry. MODE_SOLID activates these
    // sentinel palettes in GeometryEngine::drawMerkaba().
    static CRGBPalette16 getMerkabaPalette(bool fourColorSymmetry) {
        return getDynamicContrastPalette(fourColorSymmetry ? CRGB::White : CRGB::Gray);
    }

    // Shape color pairs (Gray sentinel): c1 and c2, the two components of
    // Merkaba, Cylinder, Hourglass (cone), Hemispheres and Octahedron. The
    // owner's five hand-made splits plus Yellow / Fuchsia, the one generated
    // candidate kept from the Shape Color Audition (see
    // docs/SHAPE_COLOR_REVIEW.md). Sorted by c1's hue.
    struct ShapeColorPair {
        const char *name;
        CRGB c1, c2;
    };
    static const ShapeColorPair *shapeColorPairs(uint8_t &count) {
        static const ShapeColorPair pairs[] = {
            {"Fire & Ice Split", CRGB::Red, CRGB::Green},
            {"Toxic Split", CRGB::Red, CRGB::Blue},
            {"Pharaoh Split", CRGB::Gold, CRGB::Blue},
            {"Yellow / Fuchsia", CRGB(255, 255, 0), CRGB(255, 0, 191)},
            {"Villain Split", CRGB::Green, CRGB::Purple},
            {"Cyberpunk Split", CRGB::Cyan, CRGB::DeepPink},
        };
        count = uint8_t(sizeof(pairs) / sizeof(pairs[0]));
        return pairs;
    }

    // Symmetric ends: Hemispheres color their two caps from pal[1] and pal[2];
    // both caps take c1 and the body takes c2 (Cylinder's split). The Hourglass
    // keeps the pair: top c1, bottom c2.
    static CRGBPalette16 mirrorShapeEnds(CRGBPalette16 pal) {
        pal[3] = pal[2];
        pal[2] = pal[1];
        return pal;
    }

    static CRGBPalette16 getDynamicContrastPalette(CRGB sentinel) {
        CRGBPalette16 pal = CRGBPalette16(CRGB(CRGB::Black));
        pal[0] = sentinel; // Keep the sentinel at Index 0 so GeometryEngine knows it's a hack

        if (sentinel == CRGB(CRGB::White)) {
            // The Merkaba 4-Color Symmetry.
            pal[1] = CRGB::Red;
            pal[2] = CRGB::Green;
            pal[3] = CRGB::Blue;
            pal[4] = CRGB::DarkViolet;
            strcpy(getPaletteNameBuffer(), "Merkaba Red / Green / Blue / Dark Violet");
            logColor("Merkaba", "Red / Green / Blue / Dark Violet");
            return pal;
        }

        if (sentinel == CRGB(CRGB::Gray)) {
            uint8_t count;
            const ShapeColorPair &pair = shapeColorPairs(count)[random8(count)];
            pal[1] = pair.c1; // Primary component
            pal[2] = pair.c2; // Secondary component
            pal[3] = pair.c2; // Hemispheres' body (mirrorShapeEnds sets the same)
            strcpy(getPaletteNameBuffer(), pair.name);
#if CUBINA_LOG_ANIMATION_COLORS
            Serial.printf("Colors | Shape components | %s | #%02X%02X%02X / #%02X%02X%02X\n",
                          pair.name, pair.c1.r, pair.c1.g, pair.c1.b, pair.c2.r, pair.c2.g, pair.c2.b);
#endif
            return pal;
        }

        return CRGBPalette16(sentinel);
    }
};

struct TextureState {
    // Axis caches and their initialization loops below support up to 16
    // samples per axis. Reject a larger canvas before indexing those caches.
    static_assert(RNDR_X <= 16 && RNDR_Y <= 16 && RNDR_Z <= 16,
                  "TextureState axis caches support render dimensions up to 16");
    ShaderMode mode;      // The Unified Engine Mode
    
    uint32_t phase;
    float internalPhase;  // Precise Time Tracking
    float speedMultiplier;// Speed Scaling
    uint8_t scale; 
    CRGBPalette16 palette; 
    bool drawBalls; 
    const TextureState *cylinderCaps = nullptr;
    
    uint8_t hX[16], hY[16], hZ[16];
    float mbX[3], mbY[3], mbZ[3];

    // --- Add the distortion wave cache ---
    uint32_t dwA, dwA2, dwA3;
    
    // Per-axis values, worked out once a frame instead of once a light.
    uint8_t wR_X[16], wR_Y[16], wR_Z[16];
    uint8_t wG_X[16], wG_Y[16], wG_Z[16];
    uint8_t wB_X[16], wB_Y[16], wB_Z[16];
    
    uint32_t dSq0_X[16], dSq0_Y[16], dSq0_Z[16];
    uint32_t dSq1_X[16], dSq1_Y[16], dSq1_Z[16];
    uint32_t dSq2_X[16], dSq2_Y[16], dSq2_Z[16];

   // ------------------------------------------
    // The paint + brush constructor
    // ------------------------------------------
    TextureState(ShaderMode sm = MODE_SOLID, CRGBPalette16 pal = PartyColors_p, float speedMult = 1.0f, uint8_t s = (RNDR_X > 8 ? 64 : 128), bool db = true)
    //TextureState(ShaderMode sm, CRGBPalette16 pal = PartyColors_p, float speedMult = 1.0f, uint8_t s = (RNDR_X > 8 ? 64 : 128), bool db = true) 
        : mode(sm), phase(0), internalPhase(0.0f), speedMultiplier(speedMult), scale(s), palette(pal), drawBalls(db) {    
        initMath();
    }

    // ------------------------------------------
    // Clock engine
    // ------------------------------------------
    void advance(uint32_t deltaMs) {
        // Base speed: 0.2 phase units per millisecond (~3 phase per 15ms)
        float basePhasePerMs = 0.2f; 
        
        // Natural Gearing: Metaballs look best when they run slightly faster
        if (mode == MODE_DISTANCE_FIELD) {
            basePhasePerMs = 0.4f; 
        }

        internalPhase += basePhasePerMs * speedMultiplier * (float)deltaMs;
        phase = (uint32_t)internalPhase;
        
        initMath(); // Re-calculate dynamic fields (Metaballs, Hiphotic)
    }

    void initMath() {
        if (mode == MODE_HIPHOTIC) {
            uint32_t slowPhase = phase / 2; 
            uint8_t p3 = slowPhase / 3;
            uint8_t p4 = slowPhase / 4;
            uint8_t p5 = slowPhase / 5;
            for (int i = 0; i < 16; i++) {
                hX[i] = cos8((i * scale >> 4) + p3);
                hY[i] = sin8((i * scale >> 4) + p4);
                hZ[i] = cos8((i * scale >> 4) + p5);
            }
        }
       else if (mode == MODE_DISTORTION_WAVES) {
            // Adapted from WLED's Distortion Waves (ldirko, blazoncek) with a
            // third axis: three warped ripples, each around a wandering center.
            uint8_t waveSpeed = (uint8_t)(4.0f * speedMultiplier);
            uint8_t waveScale = max((int)1, (int)(scale / 32));

            dwA = (uint32_t)(internalPhase / 6.0f); 
            dwA2 = dwA / 2;
            dwA3 = dwA / 3;

            uint32_t xMax = RNDR_X * waveScale;
            uint32_t yMax = RNDR_Y * waveScale;
            uint32_t zMax = RNDR_Z * waveScale;

            // Safe BPM calculation to prevent negative integer wrap-arounds
            uint8_t s0 = waveSpeed < 10 ? 10 - waveSpeed : 1;
            uint8_t s1 = waveSpeed < 12 ? 12 - waveSpeed : 1;
            uint8_t s2 = waveSpeed < 13 ? 13 - waveSpeed : 1;
            uint8_t s3 = waveSpeed < 14 ? 14 - waveSpeed : 1;
            uint8_t s4 = waveSpeed < 15 ? 15 - waveSpeed : 1;
            uint8_t s5 = waveSpeed < 17 ? 17 - waveSpeed : 1;

            // The three wandering centers.
            int32_t cx0 = beatsin16(s0, 0, xMax); int32_t cy0 = beatsin16(s1, 0, yMax); int32_t cz0 = beatsin16(s0, 0, zMax);
            int32_t cx1 = beatsin16(s2, 0, xMax); int32_t cy1 = beatsin16(s4, 0, yMax); int32_t cz1 = beatsin16(s3, 0, zMax);
            int32_t cx2 = beatsin16(s5, 0, xMax); int32_t cy2 = beatsin16(s3, 0, yMax); int32_t cz2 = beatsin16(s4, 0, zMax);

            // Pre-calculate all heavy math per axis
            // The matrix maxes out at 16, so we only run this loop 16 times!
            for (int i = 0; i < 16; i++) {
                int32_t si = (i + 1) * waveScale;
                
                // Pre-square the distances
                dSq0_X[i] = (si - cx0)*(si - cx0); dSq0_Y[i] = (si - cy0)*(si - cy0); dSq0_Z[i] = (si - cz0)*(si - cz0);
                dSq1_X[i] = (si - cx1)*(si - cx1); dSq1_Y[i] = (si - cy1)*(si - cy1); dSq1_Z[i] = (si - cz1)*(si - cz1);
                dSq2_X[i] = (si - cx2)*(si - cx2); dSq2_Y[i] = (si - cy2)*(si - cy2); dSq2_Z[i] = (si - cz2)*(si - cz2);

                // Pre-calculate the inner cos8 warp shifts
                uint8_t iShift = i << 3;
                wR_X[i] = cos8((iShift + dwA) & 255); wR_Y[i] = cos8((iShift - dwA2) & 255); wR_Z[i] = cos8((iShift + dwA3) & 255);
                wG_X[i] = cos8((iShift - dwA2) & 255); wG_Y[i] = cos8((iShift + dwA3) & 255); wG_Z[i] = cos8((iShift + dwA + 32) & 255);
                wB_X[i] = cos8((iShift + dwA3) & 255); wB_Y[i] = cos8((iShift - dwA) & 255); wB_Z[i] = cos8((iShift + dwA2 + 64) & 255);
            }
        }
        else if (mode == MODE_DISTANCE_FIELD) {
            float cx = RNDR_CX, cy = RNDR_CY, cz = RNDR_CZ;
            float rx = (RNDR_X > 4) ? (RNDR_X / 2.0f) - 1.0f : 1.0f;
            float ry = (RNDR_Y > 4) ? (RNDR_Y / 2.0f) - 1.0f : 1.0f;
            float rz = (RNDR_Z > 4) ? (RNDR_Z / 2.0f) - 1.0f : 1.0f;

            mbX[0] = cx + (sin16((uint16_t)(phase * 11)) / 32768.0f) * rx;
            mbY[0] = cy + (cos16((uint16_t)(phase * 13)) / 32768.0f) * ry;
            mbZ[0] = cz + (sin16((uint16_t)(phase * 17)) / 32768.0f) * rz;

            mbX[1] = cx + (cos16((uint16_t)(phase * 19)) / 32768.0f) * rx;
            mbY[1] = cy + (sin16((uint16_t)(phase * 23)) / 32768.0f) * ry;
            mbZ[1] = cz + (cos16((uint16_t)(phase * 29)) / 32768.0f) * rz;

            mbX[2] = cx + (sin16((uint16_t)(phase * 31)) / 32768.0f) * rx;
            mbY[2] = cy + (cos16((uint16_t)(phase * 37)) / 32768.0f) * ry;
            mbZ[2] = cz + (sin16((uint16_t)(phase * 41)) / 32768.0f) * rz;
        }
    }

    // Material-defined contours can share the same full-brightness palette
    // sampling as coordinate shaders, with an independently advancing phase.
    inline CRGB getFlowColor(uint8_t contourIndex) const {
        return ColorFromPalette(palette, uint8_t(contourIndex + phase), 255, LINEARBLEND);
    }

    inline CRGB getColor(uint8_t x, uint8_t y, uint8_t z) const {
        if (mode == MODE_SOLID)  return palette[0];

        if (mode == MODE_SOAP) {
            return ColorFromPalette(palette, TextureDetail::soapIndex(x, y, z, uint32_t(internalPhase * 240.0f)),
                                    255, LINEARBLEND);
        }
        if (mode == MODE_WAVING_CELL) {
            return ColorFromPalette(palette, TextureDetail::wavingCellIndex(x, y, z, internalPhase * 5.0f),
                                    255, LINEARBLEND);
        }
        
        // Inspired by WLED's Hiphotic (ldirko, Andrew Tuline).
        if (mode == MODE_HIPHOTIC) {
            uint8_t math_val = sin8(hX[x] + hY[y] + hZ[z] + ((phase * 3) / 4));
            return CHSV(math_val, 255, 255);
        }
        if (mode == MODE_UNIFORM_CYCLE) return ColorFromPalette(palette, phase / 2, 255, LINEARBLEND);
        if (mode == MODE_SPATIAL_GRADIENT) return ColorFromPalette(palette, (x * 11 + y * 7 + z * 13), 255, LINEARBLEND);
        if (mode == MODE_LINEAR_FLOW) return getFlowColor(uint8_t(x * 11 + y * 7 + z * 13));
        
        if (mode == MODE_NOISE_FIELD) {
            // 16-bit noise on fractional time (Noise Field looked jerky).
            // inoise8 moves in steps of 2 and sometimes steps back, and the x2
            // below made each light stall about half the frames, then jump 4
            // palette steps. Same field and scale; the values are stretched
            // about 1.17x around the middle to match inoise8's spread (sd 33.6
            // vs 28.6).
            // Off the lattice (a full box looked blocky).
            // At the default scale one noise cell is exactly the cube, and
            // Perlin noise is pinned to its middle value on the lattice, so
            // the pattern lined up with the box edges and slid straight up
            // through it. Fractional offsets move the lattice off the cube,
            // and the drift leans a little in x and y.
            constexpr uint32_t offsetX = 0x5EB8, offsetY = 0x9C28, offsetZ = 0x3AE1; // 0.37, 0.61, 0.23 cell
            const uint32_t time = uint32_t(internalPhase * 256.0f);
            const int noise = int(inoise16((uint32_t(x * scale >> 2) << 8) + offsetX + (time >> 2),
                                           (uint32_t(y * scale >> 2) << 8) + offsetY + (time >> 3),
                                           (uint32_t(z * scale >> 2) << 8) + offsetZ + time) >> 8);
            const int rawNoise = 128 + (noise - 128) * 47 / 40;
            uint8_t colorIndex = uint8_t(rawNoise * 2 - int(phase));
            return ColorFromPalette(palette, colorIndex, 255, LINEARBLEND);
        }
        if (mode == MODE_SCATTER) return ColorFromPalette(palette, (x * 71 + y * 31 + z * 113 + phase), 255, LINEARBLEND);
        
        if (mode == MODE_DISTANCE_FIELD) {
            float sum = 0.0f;
            bool isCore = false;
            for(int i = 0; i < 3; i++) {
                float distSq = ((float)x - mbX[i]) * ((float)x - mbX[i]) + ((float)y - mbY[i]) * ((float)y - mbY[i]) + ((float)z - mbZ[i]) * ((float)z - mbZ[i]);
                if (distSq < 0.1f) distSq = 0.1f; 
                //sum += 12.0f / distSq; 
                // 8x8 gets a mass of 12. 16x16 gets a massive aura of 48.
                float auraMass = (RNDR_X > 8) ? 48.0f : 12.0f;
                sum += auraMass / distSq;
                if (drawBalls && distSq <= 1.0f) isCore = true;
            }
            if (isCore) return CRGB::White;
            return ColorFromPalette(palette, min(255, (int)(sum * 64)) + (phase / 2), 255, LINEARBLEND);
        }
       if (mode == MODE_DISTORTION_WAVES) {
            
            // 1. Fetch and sum the pre-calculated 3D grid warps
            uint8_t rdistort = cos8((wR_X[x] + wR_Y[y] + wR_Z[z]) & 255) >> 1;
            uint8_t gdistort = cos8((wG_X[x] + wG_Y[y] + wG_Z[z]) & 255) >> 1;
            uint8_t bdistort = cos8((wB_X[x] + wB_Y[y] + wB_Z[z]) & 255) >> 1;

            // 2. Fetch the pre-calculated squared distances, sum them, and shift by 7
            uint32_t dSq0 = (dSq0_X[x] + dSq0_Y[y] + dSq0_Z[z]) >> 7;
            uint8_t valueR = cos8(rdistort + ((dwA - dSq0) << 1));

            uint32_t dSq1 = (dSq1_X[x] + dSq1_Y[y] + dSq1_Z[z]) >> 7;
            uint8_t valueG = cos8(gdistort + ((dwA2 - dSq1) << 1));

            uint32_t dSq2 = (dSq2_X[x] + dSq2_Y[y] + dSq2_Z[z]) >> 7;
            uint8_t valueB = cos8(bdistort + ((dwA3 - dSq2) << 1));

            // 3. Average the three ripples.
            uint8_t brightness = ((uint16_t)valueR + valueG + valueB) / 3;
            return ColorFromPalette(palette, brightness, 255, LINEARBLEND);
        }
        return CRGB::Black;
    }
};


// Stateful Soap brush, inspired by WLED's Soap (Stepko, blazoncek). The caller owns the scratch space for one field.
// Store palette positions so a full 16-cube fits in the shared arena.
class SoapTextureState {
public:
    static constexpr size_t ScratchBytes = size_t(RNDR_X) * RNDR_Y * RNDR_Z
        + RNDR_X * RNDR_Y + RNDR_X * RNDR_Z + RNDR_Y * RNDR_Z;

    SoapTextureState(const CRGBPalette16 &palette, uint8_t *scratch, uint32_t seed)
        : palette_(palette), field_(scratch), seed_(seed) {
        const int dims[] = {RNDR_X, RNDR_Y, RNDR_Z};
        for (int z = 0; z < RNDR_Z; ++z) {
            for (int y = 0; y < RNDR_Y; ++y) {
                for (int x = 0; x < RNDR_X; ++x) {
                    const int position[] = {x, y, z};
                    field_[index(x, y, z)] = TextureDetail::soapPalettePosition(noiseAt(position, dims));
                }
            }
        }
        // Seed the line filters on the first sweep.
        sweep(0, true);
    }

    void advance(uint32_t deltaMs) {
        // Time controls both the moving noise slice and the amount carried
        // per frame. Cap missed time so a long stall cannot jump the field.
        deltaMs = min(deltaMs, uint32_t(60));
        if (deltaMs == 0) return;
        phase_ += 48 * deltaMs;
        sweep(deltaMs, false);
    }

    CRGB getColor(uint8_t x, uint8_t y, uint8_t z) const {
        return ColorFromPalette(palette_, field_[index(x, y, z)], 255, LINEARBLEND);
    }

private:
    CRGBPalette16 palette_;
    uint8_t *field_;
    uint32_t seed_;
    uint32_t phase_ = 0;

    static size_t index(int x, int y, int z) {
        return x + RNDR_X * (y + RNDR_Y * z);
    }

    uint8_t noiseAt(const int position[3], const int dims[3]) const {
        return TextureDetail::soapNoise(seed_, phase_, position[0] * (160000 / dims[0]),
                                        position[1] * (160000 / dims[1]), position[2] * (160000 / dims[2]));
    }

    void sweep(uint32_t deltaMs, bool initialize) {
        const int dims[] = {RNDR_X, RNDR_Y, RNDR_Z};
        const int strides[] = {1, RNDR_X, RNDR_X * RNDR_Y};
        uint8_t *lineNoise = field_ + size_t(RNDR_X) * RNDR_Y * RNDR_Z;
        constexpr int maxSide = RNDR_X > RNDR_Y ? RNDR_X : RNDR_Y;
        uint8_t line[maxSide > RNDR_Z ? maxSide : RNDR_Z];
        for (int axis = 0; axis < 3; ++axis) {
            const int uAxis = (axis + 1) % 3;
            const int vAxis = (axis + 2) % 3;
            int position[3];
            for (position[vAxis] = 0; position[vAxis] < dims[vAxis]; ++position[vAxis]) {
                for (position[uAxis] = 0; position[uAxis] < dims[uAxis]; ++position[uAxis]) {
                    position[axis] = 0;
                    const uint8_t noise = noiseAt(position, dims);
                    uint8_t &filtered = *lineNoise++;
                    if (initialize) {
                        filtered = noise;
                        continue;
                    }
                    filtered = uint8_t((3 * filtered + noise + 2) / 4);
                    const int shift = (int(filtered) - 128) * int(deltaMs) / 8;
                    const int whole = shift >= 0 ? shift / 256 : (shift - 255) / 256;
                    const uint8_t fraction = uint8_t(shift - whole * 256);
                    const int stride = strides[axis];
                    uint8_t *base = field_ + index(position[0], position[1], position[2]);

                    const auto sample = [&](int source) {
                        if (source >= 0 && source < dims[axis]) return base[source * stride];
                        // Newly exposed edges take fresh dye from the noise field.
                        position[axis] = source;
                        return TextureDetail::soapPalettePosition(noiseAt(position, dims));
                    };
                    for (int i = 0; i < dims[axis]; ++i) {
                        const uint8_t a = sample(i + whole);
                        const uint8_t b = sample(i + whole + 1);
                        // Follow the short way around the palette's wrap.
                        const int difference = int(uint8_t(b - a + 128)) - 128;
                        const int offset = difference * fraction;
                        const int rounded = (offset >= 0 ? offset + 128 : offset - 128) / 256;
                        line[i] = uint8_t(a + rounded);
                    }
                    for (int i = 0; i < dims[axis]; ++i) base[i * stride] = line[i];
                }
            }
        }
    }
};

// Box-only study brushes. Deliberately separate from ShaderMode and every
// production random picker until the owner accepts individual materials.
namespace TextureStudies {
    enum class Brush { XorLattice, Voronoi, SymmetryFold };
    inline const char* name(Brush brush) {
        static const char *names[] = {"XOR Lattice", "Voronoi Cells", "Symmetry Fold"};
        return names[unsigned(brush)];
    }
    struct Settings {
        float zoom = 1, phase = 0, intensity = 1, xorFadeSeconds = .4f, cellBlendVoxels = .65f, evolutionSpeed = 1;
        // Revert both motion and boundary material to the fractured-crystal
        // audition preceding constant-speed motion and multi-cell RGB blending.
        bool fracturedVoronoi = false;
    };
    struct BoxBrush {
        Brush brush, foldSource;
        Settings settings;
        float time;
        float seeds[8][3]{};
        mutable const CRGBPalette16 *cachedPalette = nullptr;
        mutable CHSV cellHues[8]{};
        mutable CRGB cellColors[8]{};
        BoxBrush(Brush selected, float seconds, const Settings &inputs, Brush source = Brush::XorLattice)
            : brush(selected), foldSource(source), settings(inputs), time(seconds) {
            for (unsigned i = 0; i < 8; ++i) {
                const float p = i * 2.39996323f;
                if (settings.fracturedVoronoi) {
                    const float t = time * settings.evolutionSpeed;
                    seeds[i][0] = RNDR_CX + .44f * (RNDR_X - 1) * sinf(t * .19f + p);
                    seeds[i][1] = RNDR_CY + .44f * (RNDR_Y - 1) * sinf(t * .23f + p * 1.7f);
                    seeds[i][2] = RNDR_CZ + .44f * (RNDR_Z - 1) * cosf(t * .17f + p * 1.3f);
                    continue;
                }
                // Independent tilted circles have constant arc speed, unlike
                // separate sine coordinates which stall at their turning points.
                // Equal linear speed at different radii keeps the cells evolving
                // without making the whole pattern rotate as a rigid body.
                const float span = min(RNDR_X, min(RNDR_Y, RNDR_Z)) - 1;
                const float radius = .44f * span * (.78f + .22f * i / 7);
                const float tilt = .35f + i * .31f;
                const float angle = p + time * max(0.0f, settings.evolutionSpeed) * (.075f * span) / max(.01f, radius);
                const float u = radius * cosf(angle), v = radius * sinf(angle);
                seeds[i][0] = RNDR_CX + cosf(p) * u - sinf(p) * cosf(tilt) * v;
                seeds[i][1] = RNDR_CY + sinf(p) * u + cosf(p) * cosf(tilt) * v;
                seeds[i][2] = RNDR_CZ + sinf(tilt) * v;
            }
        }
        static float smooth(float a, float b, float v) { return Easing::smoothStep((v - a) / (b - a)); }
        static CHSV seedHSV(const CRGBPalette16 &palette, unsigned seed) {
            CRGB color = ColorFromPalette(palette, uint8_t(seed * 32), 255);
            if (!max(color.r, max(color.g, color.b)))
                color = ColorFromPalette(RainbowColors_p, uint8_t(seed * 32), 255);
            return rgb2hsv_approximate(PaletteUtils::fullValue(color));
        }
        void prepareColors(const CRGBPalette16& palette) const {
            if (cachedPalette == &palette) return;
            // Rebuilt once per sampler/frame, never once per voxel. Canonical
            // HSV endpoints keep uniform interiors continuous with edge blends.
            for (unsigned i = 0; i < 8; ++i) {
                cellHues[i] = seedHSV(palette, i);
                hsv2rgb_rainbow(cellHues[i], cellColors[i]);
                cellColors[i] = PaletteUtils::fullValue(cellColors[i]);
            }
            cachedPalette=&palette;
        }
        CRGB mixSeeds(unsigned first, unsigned second, uint8_t amount) const {
            // Canonical seed order also resolves opposite-hue ties consistently
            // when crossing from one side of a cell boundary to the other.
            if (first > second) {
                const unsigned swap = first;
                first = second;
                second = swap;
                amount = 255 - amount;
            }
            if (!amount) return cellColors[first];
            if (amount == 255) return cellColors[second];
            const CHSV mixed = blend(cellHues[first], cellHues[second], amount, SHORTEST_HUES);
            CRGB result;
            hsv2rgb_rainbow(mixed, result);
            return PaletteUtils::fullValue(result);
        }
        CRGB sample(float x, float y, float z, const CRGBPalette16 &palette) const {
            Brush mode = brush;
            if (mode == Brush::SymmetryFold) {
                // Mirror a centered copy of the source inside each octant.
                x = fabsf(x) - RNDR_CX * .5f;
                y = fabsf(y) - RNDR_CY * .5f;
                z = fabsf(z) - RNDR_CZ * .5f;
                mode = foldSource;
            }
            x *= settings.zoom;
            y *= settings.zoom;
            z *= settings.zoom;
            if (mode == Brush::XorLattice) {
                const float stepTime = time / .8f;
                const int step = int(floorf(stepTime));
                const float cross = smooth(0, max(.01f, settings.xorFadeSeconds), (stepTime - step) * .8f);
                const float block = max(2.0f, min(RNDR_X, min(RNDR_Y, RNDR_Z)) / 4.0f);
                const auto at = [&](int shift) {
                    const int a = int(floorf(x / block)) + shift, b = int(floorf(y / block)) + shift / 2,
                              c = int(floorf(z / block)) - shift / 3;
                    return ColorFromPalette(palette, uint8_t(((a ^ (b * 2) ^ (c * 4)) & 7) * 32 + int(settings.phase)),
                                            255);
                };
                CRGB color = blend(at(step - 1), at(step), uint8_t(cross * 255));
                color.nscale8(uint8_t(255 * constrain(settings.intensity, 0.0f, 1.0f)));
                return color;
            } else {
                float distances[8], first = 1e9f;
                unsigned closest = 0;
                for (unsigned i = 0; i < 8; ++i) {
                    const float a = x + RNDR_CX - seeds[i][0], b = y + RNDR_CY - seeds[i][1],
                                c = z + RNDR_CZ - seeds[i][2];
                    const float d = a * a + b * b + c * c;
                    distances[i] = d;
                    if (d < first) {
                        first = d;
                        closest = i;
                    }
                }
                prepareColors(palette);
                CRGB color = cellColors[closest];
                if (settings.fracturedVoronoi && settings.cellBlendVoxels > 0) {
                    unsigned runner = closest;
                    float second = 1e9f;
                    for (unsigned i = 0; i < 8; ++i)
                        if (i != closest && distances[i] < second) {
                            second = distances[i];
                            runner = i;
                        }
                    const float dx = seeds[closest][0] - seeds[runner][0], dy = seeds[closest][1] - seeds[runner][1],
                                dz = seeds[closest][2] - seeds[runner][2];
                    const float separation = sqrtf(dx * dx + dy * dy + dz * dz);
                    const float edgeDistance = (second - first) / (2 * max(.001f, separation));
                    const float weight = .5f * (1 - smooth(0, settings.cellBlendVoxels, edgeDistance));
                    color = mixSeeds(closest, runner, uint8_t(lroundf(weight * 255)));
                } else if (settings.cellBlendVoxels > 0) {
                    // Blend every nearby site, not just a changing nearest pair.
                    // The distance-difference denominator is canvas-fixed: no
                    // discontinuity when ownership changes at a triple junction.
                    // 2*span converts squared-distance differences to a narrow
                    // approximate boundary band without a sqrt for each site.
                    const float width = 2 * (min(RNDR_X, min(RNDR_Y, RNDR_Z)) - 1) * settings.cellBlendVoxels;
                    float red = 0, green = 0, blue = 0, total = 0;
                    for (unsigned i = 0; i < 8; ++i) {
                        const float weight = 1 - smooth(0, width, distances[i] - first);
                        red += weight * cellColors[i].r;
                        green += weight * cellColors[i].g;
                        blue += weight * cellColors[i].b;
                        total += weight;
                    }
                    color = PaletteUtils::fullValue(CRGB(uint8_t(lroundf(red / total)), uint8_t(lroundf(green / total)),
                                                         uint8_t(lroundf(blue / total))));
                }
                color.nscale8(uint8_t(255 * constrain(settings.intensity, 0.0f, 1.0f)));
                return color;
            }
        }
    };
}

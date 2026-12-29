#pragma once
#include "GeometryEngine.h"
#include "AnimationStudySupport.h"
#include "AppMemory.h"

// Filled, self-similar contours: new shapes emerge at the center and existing
// ones expand off the face. Fixed orientation, no rotation or breathing reset.
class Kaleidoscope {
public:
    enum class Look { HexagonStar, HexagonDiamond };
    static constexpr unsigned LayerCount = 6;
    struct Settings {
        float layerSpacing = .24f;
        float layersPerSecond = .8f;
        float boundaryFeather = 1.25f;
        float colorStepsPerSecond = 4;
    };
    struct Layer {
        float radius, hue;
        bool secondary;
    };
    struct Frame {
        Layer layers[LayerCount];
        float hueDrift = 0;
        Settings settings;
    };
    static const char *name(Look look) { return look == Look::HexagonStar ? "Hexagon + Star" : "Hexagon + Diamond"; }
    static Frame frame(float seconds, const Settings &settings) {
        Frame result;
        result.settings = settings;
        const float travel = seconds * settings.layersPerSecond;
        const int generation = int(floorf(travel));
        const float phase = travel - generation;
        for (unsigned i = 0; i < LayerCount; ++i) {
            const int identity = int(i) - generation;
            const bool secondary = (identity % 2) != 0;
            result.layers[i] = {settings.layerSpacing * (i + phase), identity * 97.f, secondary};
        }
        result.hueDrift = seconds * settings.colorStepsPerSecond;
        return result;
    }
    // How far out each light sits in the two shape families. The shapes never
    // turn, so this is worked out once per run and only looked up in a frame.
    static constexpr unsigned Side = RNDR_X > RNDR_Y ? (RNDR_X > RNDR_Z ? RNDR_X : RNDR_Z)
                                                     : (RNDR_Y > RNDR_Z ? RNDR_Y : RNDR_Z);
    struct Gauges {
        struct Cell {
            float hex, other;
        };
        Cell cells[3][Side * Side];
        float hexInverse[3], otherInverse[3];
    };
    static float otherGauge(Look look, float u, float v) {
        return look == Look::HexagonStar ? GeometryEngine::starPolygonGauge(u, v, 6, .50f)
                                         : GeometryEngine::regularPolygonGauge(u, v, 4, 0) / .72f;
    }
    static void prepare(Look look, Gauges &gauges) {
        const unsigned dims[3] = {RNDR_X, RNDR_Y, RNDR_Z};
        const float slope = (1 - .5f * cosf(PI / 6)) / (.5f * sinf(PI / 6));
        const float inverse = look == Look::HexagonStar ? 1 / sqrtf(1 + slope * slope) : .72f * cosf(PI / 4);
        for (unsigned axis = 0; axis < 3; ++axis) {
            const unsigned across = dims[axis == 0 ? 1 : 0], up = dims[axis == 2 ? 1 : 2];
            const float w = (across - 1) * .5f, h = (up - 1) * .5f;
            const float scale = min(w, h), u = w / scale, v = h / scale;
            // Normalize both families to the face boundary before spacing them.
            // Exponential radii left a huge final band; linear spacing keeps the
            // second family cutting through the outer region throughout travel.
            float hexExtent = 0, otherExtent = 0;
            for (unsigned edge = 0; edge < 4; ++edge)
                for (unsigned sample = 0; sample <= 32; ++sample) {
                    const float t = -1 + sample / 16.f;
                    const float x = edge < 2 ? (edge ? u : -u) : t * u;
                    const float y = edge < 2 ? t * v : (edge == 2 ? -v : v);
                    hexExtent = max(hexExtent, GeometryEngine::regularPolygonGauge(x, y, 6, 0));
                    otherExtent = max(otherExtent, otherGauge(look, x, y));
                }
            for (unsigned b = 0; b < up; ++b)
                for (unsigned a = 0; a < across; ++a) {
                    const float x = (a - w) / scale, y = (b - h) / scale;
                    gauges.cells[axis][b * Side + a] = {GeometryEngine::regularPolygonGauge(x, y, 6, 0) / hexExtent,
                                                        otherGauge(look, x, y) / otherExtent};
                }
            gauges.hexInverse[axis] = cosf(PI / 6) * hexExtent;
            gauges.otherInverse[axis] = inverse * otherExtent;
        }
    }
    static float paletteAt(const Frame &state, const Gauges &gauges, unsigned axis, float u, float v, float scale) {
        const unsigned dims[3] = {RNDR_X, RNDR_Y, RNDR_Z};
        const unsigned a = unsigned(lroundf(u * scale + (dims[axis == 0 ? 1 : 0] - 1) * .5f));
        const unsigned b = unsigned(lroundf(v * scale + (dims[axis == 2 ? 1 : 2] - 1) * .5f));
        const Gauges::Cell &cell = gauges.cells[axis][b * Side + a];
        float hue = state.layers[LayerCount - 1].hue, hexEdge = 0, otherEdge = 0;
        // Paint outside to inside. Shapes may cross their neighboring contour;
        // those cuts form symmetric color patches rather than black holes.
        for (int i = int(LayerCount) - 1; i >= 0; --i) {
            const Layer &layer = state.layers[i];
            const float gauge = layer.secondary ? cell.other : cell.hex;
            const float inverse = layer.secondary ? gauges.otherInverse[axis] : gauges.hexInverse[axis];
            // New contours start at zero radius, not a suddenly appearing
            // finite outline. Six slots include the fully offscreen tail.
            const float birth = constrain(layer.radius * scale / .5f, 0.f, 1.f);
            const float coverage = birth * GeometryEngine::contourFillCoverage(gauge, layer.radius, scale, inverse,
                                                                               state.settings.boundaryFeather);
            hue += (layer.hue - hue) * coverage;
            const float edge = birth * constrain(1 - fabsf(gauge - layer.radius) * scale * inverse / .85f, 0.f, 1.f);
            if (layer.secondary)
                otherEdge = max(otherEdge, edge);
            else
                hexEdge = max(hexEdge, edge);
        }
        // Highlight crossings with a third rainbow hue. Palette-space blending
        // remains fully lit and never mixes complementary RGB toward white.
        return hue + state.hueDrift + 80 * hexEdge * otherEdge;
    }
    static void drawFrame(const Gauges &gauges, float seconds, const Settings &settings) {
        const Frame state = frame(seconds, settings);
        GeometryEngine::paintCubeSurface([&](unsigned face, float u, float v,
                                             float scale) { return paletteAt(state, gauges, face / 2, u, v, scale); },
                                         [](float position) {
                                             return ColorFromPalette(RainbowColors_p,
                                                                     uint8_t(int(lroundf(position)) & 255), 255);
                                         });
    }
    static void drawFrame(const Gauges &gauges, float seconds) { drawFrame(gauges, seconds, Settings{}); }
    static void animate(uint32_t durationMs, Look look) {
        static_assert(sizeof(Gauges) <= SHARED_APP_MEMORY_BYTES, "The gauges must fit the animation arena");
        Gauges &gauges = *reinterpret_cast<Gauges *>(SharedAppMemory);
        prepare(look, gauges);
        AmbientMotion::run(
            name(look), durationMs, [](float, float) {}, [&](float seconds) { drawFrame(gauges, seconds); },
            sizeof(Frame), sizeof(Gauges), false);
    }
};

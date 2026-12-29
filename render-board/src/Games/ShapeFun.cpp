#include "ShapeFun.h"
#include "AppMemory.h"
#include "Shapes.h"
#include "UARTReceiver.h"
#if CUBINA_WEB_REMOTE
#include "WebRemote.h"
#endif

namespace {
    constexpr int KINDS = 10;  // ShapeType, in its order; TouchPadPage.h's shapes too
    constexpr uint32_t FADE_MS = 3000;
    constexpr int MAX_SHAPES = 12;  // the oldest goes when a thirteenth arrives
    const char *const NAMES[KINDS] = {"box", "sphere", "ovoid", "tetrahedron", "octahedron",
                                      "merkaba", "torus", "cylinder", "hemispheres", "hourglass"};

    struct Placed {
        uint8_t kind;
        RenderMode render;
        ShaderMode shader;
        float x, y, z, radius, rx, ry, rz;
        CRGBPalette16 palette;
        uint32_t bornMs;
    };
    struct Pool {
        Placed shapes[MAX_SHAPES];
        int count;
    };
    static_assert(sizeof(Pool) <= SHARED_APP_MEMORY_BYTES, "Shape Fun fits the app arena");

    // Our shapes' draw functions (GeometryEngine), with the radius that fills
    // a 16-wide canvas, as Shapes' own table has them.
    struct Kind {
        DrawShapeFunc draw;
        float fill;
    };
    Kind kindOf(int k) {
        switch (k) {
            case SHAPE_SPHERE:      return {(DrawShapeFunc)GeometryEngine::drawSphere, 8.0f};
            case SHAPE_OVOID:       return {(DrawShapeFunc)GeometryEngine::drawOvoid, 6.0f};
            case SHAPE_TETRAHEDRON: return {(DrawShapeFunc)GeometryEngine::drawTetrahedron, 7.5f};
            case SHAPE_OCTAHEDRON:  return {(DrawShapeFunc)GeometryEngine::drawOctahedron, 10.5f};
            case SHAPE_MERKABA:     return {(DrawShapeFunc)GeometryEngine::drawMerkaba, 6.5f};
            case SHAPE_TORUS:       return {(DrawShapeFunc)GeometryEngine::drawTorus, 5.5f};
            case SHAPE_CYLINDER:    return {GeometryEngine::drawCylinder, 7.0f};
            case SHAPE_HEMISPHERES: return {(DrawShapeFunc)GeometryEngine::drawHemisphereHourglass, 7.5f};
            case SHAPE_HOURGLASS:   return {(DrawShapeFunc)GeometryEngine::drawHourglass, 7.5f};
            default:                return {(DrawShapeFunc)GeometryEngine::drawBox, 7.5f};
        }
    }

    // Rule 19: new colors at full value. Black becomes white, so a shape shows.
    CRGB full(CRGB c) {
        return c.r || c.g || c.b ? PaletteUtils::fullValue(c) : CRGB(255, 255, 255);
    }
    float between(float a, float b) { return a + (b - a) * random(1001) / 1000.0f; }

    void place(Pool &pool, int kind) {
        if (kind < 0 || kind >= KINDS) kind = random(KINDS);
        if (pool.count == MAX_SHAPES) {
            memmove(pool.shapes, pool.shapes + 1, sizeof(Placed) * (MAX_SHAPES - 1));
            --pool.count;
        }
        Placed &s = pool.shapes[pool.count++];
        s.kind = uint8_t(kind);
        s.radius = kindOf(kind).fill * RNDR_X / 16.0f * between(0.4f, 0.85f);
        // Anywhere, as long as most of it shows.
        const float slackX = max(0.0f, RNDR_CX - 0.6f * s.radius), slackY = max(0.0f, RNDR_CY - 0.6f * s.radius),
                    slackZ = max(0.0f, RNDR_CZ - 0.6f * s.radius);
        s.x = RNDR_CX + between(-slackX, slackX);
        s.y = RNDR_CY + between(-slackY, slackY);
        s.z = RNDR_CZ + between(-slackZ, slackZ);
        s.rx = between(0, 6.28f);
        s.ry = between(0, 6.28f);
        s.rz = between(0, 6.28f);
        // Large surfaces are drawn crisp (rule 15): solid or shell, never thin wires.
        s.render = random(2) ? RENDER_SOLID : RENDER_SHELL;
        if (random(2)) {
            const CRGB c = full(PaletteUtils::getRandomVibrantColor());
            s.palette = CRGBPalette16(c);
            s.shader = MODE_SOLID;
            Serial.printf("ShapeFun: %s r=%.1f at %.1f,%.1f,%.1f %s, color #%02X%02X%02X\n", NAMES[kind], s.radius,
                          s.x, s.y, s.z, s.render == RENDER_SOLID ? "solid" : "shell", c.r, c.g, c.b);
        } else {
            CRGBPalette16 p = PaletteUtils::getRandomPalette();
            for (int i = 0; i < 16; ++i) p[i] = full(p[i]);
            s.palette = p;
            s.shader = MODE_SPATIAL_GRADIENT;
            Serial.printf("ShapeFun: %s r=%.1f at %.1f,%.1f,%.1f %s, gradient palette #%02X%02X%02X > #%02X%02X%02X > #%02X%02X%02X\n",
                          NAMES[kind], s.radius, s.x, s.y, s.z, s.render == RENDER_SOLID ? "solid" : "shell",
                          p[0].r, p[0].g, p[0].b, p[8].r, p[8].g, p[8].b, p[15].r, p[15].g, p[15].b);
        }
        s.bornMs = millis();
    }

    // Oldest first, so the newest shape is on top.
    void drawAll(Pool &pool, uint32_t now) {
        int kept = 0;
        for (int i = 0; i < pool.count; ++i)
            if (uint32_t(now - pool.shapes[i].bornMs) < FADE_MS) pool.shapes[kept++] = pool.shapes[i];
        pool.count = kept;
        clearAll();
        for (int i = 0; i < pool.count; ++i) {
            const Placed &s = pool.shapes[i];
            // Fades on a curve, so the last second is not a long dim glow.
            const float left = 1.0f - float(now - s.bornMs) / FADE_MS;
            const uint8_t level = uint8_t(255 * left * left);
            CRGBPalette16 p = s.palette;
            for (int k = 0; k < 16; ++k) p[k].nscale8_video(level);
            TextureState tex(s.shader, p, 1.0f);
            kindOf(s.kind).draw(s.x, s.y, s.z, s.radius, s.render, tex,
                                                                 s.rx, s.ry, s.rz, false, 1.0f);
        }
    }
}

void ShapeFun::run() {
    Serial.println("Starting Shape Fun...");
    Pool &pool = *reinterpret_cast<Pool *>(SharedAppMemory);
    pool.count = 0;
    uint8_t lastButtons = 0;
    while (true) {
        const GamepadState pad = RemoteInputs::gamepad(ROLE_MASTER);
        if (pad.connected && pad.miscButtons) return;
#if CUBINA_WEB_REMOTE
        uint8_t kind;
        while (WebRemote::takeShape(kind)) place(pool, kind);
#endif
        // A gamepad: any face button drops a random shape.
        const uint8_t buttons = pad.connected ? uint8_t(pad.a | pad.b << 1 | pad.x << 2 | pad.y << 3) : 0;
        if (buttons & ~lastButtons) place(pool, -1);
        lastButtons = buttons;
        drawAll(pool, millis());
        showCube();
        delay(5);
    }
}

void ShapeFun::renderIcon(TextureState &) {
    // A few shapes in a row, in full colors.
    const CRGB colors[3] = {CRGB(255, 0, 120), CRGB(0, 200, 255), CRGB(255, 200, 0)};
    const ShapeType kinds[3] = {SHAPE_SPHERE, SHAPE_BOX, SHAPE_TETRAHEDRON};
    for (int i = 0; i < 3; ++i) {
        TextureState tex(MODE_SOLID, CRGBPalette16(colors[i]), 1.0f);
        const float r = RNDR_X / 6.0f;
        kindOf(kinds[i]).draw(RNDR_X * (i * 2 + 1) / 6.0f, RNDR_CY, RNDR_CZ - 0.5f + i, r,
                                                   RENDER_SOLID, tex, 0.4f, 0.3f * i, 0.2f, false, 1.0f);
    }
}

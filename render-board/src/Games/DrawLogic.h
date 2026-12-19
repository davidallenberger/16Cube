#pragma once
// Draw 3D: the canvas rules shared by the web task and the render task,
// without drawing or hardware (tests/draw_test.cpp). The page (DrawPage.h)
// works out which lights a finger touches; the cube only stores and shows
// them, so the page's guide shapes can grow without changing this.
//
// One byte per light: 0 empty, else a color 1..COLORS. Cell number is
// x + W * (y + D * z).
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace DrawLogic {
    constexpr uint8_t COLORS = 12;
    constexpr int MAX_CELLS = 40;       // in one message
    constexpr int MAX_MESSAGE = 4 + 3 * MAX_CELLS;

    inline int hex(char c) {
        return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
    }

    struct Cells { uint8_t color, count; uint16_t at[MAX_CELLS]; };
    // "v:<color>:<xyz><xyz>...", all single hex digits. False if any part is
    // malformed or off the canvas.
    inline bool parseCells(const char *text, int w, int d, int h, Cells &out) {
        if (strncmp(text, "v:", 2)) return false;
        const int color = hex(text[2]);
        if (color < 0 || color > COLORS || text[3] != ':') return false;
        const size_t digits = strlen(text + 4);
        if (!digits || digits % 3 || digits > size_t(3 * MAX_CELLS)) return false;
        out.color = uint8_t(color);
        out.count = 0;
        for (const char *p = text + 4; *p; p += 3) {
            const int x = hex(p[0]), y = hex(p[1]), z = hex(p[2]);
            if (x < 0 || x >= w || y < 0 || y >= d || z < 0 || z >= h) return false;
            out.at[out.count++] = uint16_t(x + w * (y + d * z));
        }
        return true;
    }

    // The surface being drawn on, shown faintly as lines. Tenths of a light.
    struct Guide {
        enum Kind : uint8_t { NONE, SHEET, BALL, BOX };
        uint8_t kind, axis;       // axis: the way a sheet faces
        int16_t x, y, z, size;    // center; ball radius or box half width
    };
    // "g:<kind>:<axis>:<x>:<y>:<z>:<size>"
    inline bool parseGuide(const char *text, Guide &out) {
        int kind, axis, x, y, z, size, used = 0;
        if (sscanf(text, "g:%1d:%1d:%4d:%4d:%4d:%4d%n", &kind, &axis, &x, &y, &z, &size, &used) != 6 || text[used]) return false;
        if (kind < 0 || kind > 3 || axis < 0 || axis > 2 || size < 0) return false;
        out = Guide{uint8_t(kind), uint8_t(axis), int16_t(x), int16_t(y), int16_t(z), int16_t(size)};
        return true;
    }

    inline int nearest(float v) { return int(v + 1000.5f) - 1000; }

    // Is this light on one of the guide's lines? A sheet shows its border, a
    // ball its three rings, a box its twelve edges.
    inline bool onGuide(const Guide &g, const int at[3], const int size[3]) {
        if (g.kind == Guide::NONE) return false;
        const float c[3] = {g.x / 10.0f, g.y / 10.0f, g.z / 10.0f}, s = g.size / 10.0f;
        if (g.kind == Guide::SHEET) {
            if (at[g.axis] != nearest(c[g.axis])) return false;
            for (int i = 0; i < 3; ++i) if (i != g.axis && (at[i] == 0 || at[i] == size[i] - 1)) return true;
            return false;
        }
        if (g.kind == Guide::BALL) {
            float far = 0;
            bool ring = false;
            for (int i = 0; i < 3; ++i) {
                const float d = at[i] - c[i];
                far += d * d;
                ring |= at[i] == nearest(c[i]);
            }
            const float in = s > 0.5f ? s - 0.5f : 0.0f;
            return ring && far >= in * in && far < (s + 0.5f) * (s + 0.5f);
        }
        int edges = 0;
        for (int i = 0; i < 3; ++i) {
            const float half = s < (size[i] - 1) / 2.0f ? s : (size[i] - 1) / 2.0f;
            const int lo = nearest(c[i] - half), hi = nearest(c[i] + half);
            if (at[i] < lo || at[i] > hi) return false;
            edges += at[i] == lo || at[i] == hi;
        }
        return edges >= 2;
    }
}

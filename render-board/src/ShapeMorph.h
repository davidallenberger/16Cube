#pragma once
#include "Easing.h"
#include "GeometryEngine.h"
#include "AnimationStudySupport.h"

// Geometry lives in GeometryEngine; this director owns only timing and material.
class ShapeMorph {
public:
    struct Settings {
        float secondsPerTransition = 2.f;
        float holdSeconds = .5f;
        float featherVoxels = .65f;
        float paletteFadeStart = .25f, paletteFadeEnd = .75f;
    };
    struct Pose {
        float blend;
        bool holding;
    };
    struct State {
        unsigned current = 0, target = 1, visit = 0;
    };
    static unsigned nextShape(unsigned current, unsigned roll) {
        // One uniform draw among four alternatives; never retry or repeat.
        return roll >= current ? roll + 1 : roll;
    }
    static void advance(State &state, unsigned visit) {
        while (state.visit < visit) {
            state.current = state.target;
            state.target = nextShape(state.current, random8(GeometryEngine::ShapeMorphField::ShapeCount - 1));
            ++state.visit;
        }
    }
    static Pose pose(float seconds, const Settings &settings) {
        const float slot = settings.holdSeconds + settings.secondsPerTransition;
        const unsigned visit = unsigned(floorf(seconds / slot));
        const float local = seconds - visit * slot;
        const float blend = Easing::smoothStep((local - settings.holdSeconds) / settings.secondsPerTransition);
        return {blend, local < settings.holdSeconds};
    }
    static float materialBlend(float morph, const Settings &settings) {
        return Easing::smoothStep((morph - settings.paletteFadeStart) /
                                  (settings.paletteFadeEnd - settings.paletteFadeStart));
    }
    static void drawFrame(float seconds, const Settings &settings, const State &state, const TextureState &texture,
                          const TextureState *nextTexture = nullptr, float growth = 1.f) {
        const Pose frame = pose(seconds, settings);
        const GeometryEngine::ShapeMorphField field{state.current, state.target, frame.blend, growth};
        const float half = min(RNDR_CX, min(RNDR_CY, RNDR_CZ));
        GeometryEngine::rasterFractalVolume(
            1.f, settings.featherVoxels,
            [&](GeometryEngine::Point3 p) {
                auto sample = field({p.x / RNDR_CX, p.y / RNDR_CY, p.z / RNDR_CZ});
                sample.distance *= half;
                return sample;
            },
            [&](GeometryEngine::FractalSample, GeometryEngine::Point3 p) {
                const uint8_t x = uint8_t(lroundf(p.x + RNDR_CX)), y = uint8_t(lroundf(p.y + RNDR_CY)),
                              z = uint8_t(lroundf(p.z + RNDR_CZ));
                const CRGB current = texture.getColor(x, y, z);
                if (!nextTexture) return current;
                return blend(current, nextTexture->getColor(x, y, z),
                             uint8_t(lroundf(255 * materialBlend(frame.blend, settings))));
            });
    }

    static void animate(uint32_t durationMs) {
        const Settings settings;
        State state;
        state.target = nextShape(state.current, random8(GeometryEngine::ShapeMorphField::ShapeCount - 1));
        const TexturePlan initial = PaletteUtils::getRandomStaticTexturePlan();
        TextureState texture(initial.sMode, initial.palette, 0.f);
        PaletteUtils::logTexture("Shape Morph initial", initial);
        const TexturePlan next = PaletteUtils::getRandomStaticTexturePlan();
        TextureState nextTexture(next.sMode, next.palette, 0.f);
        PaletteUtils::logTexture("Shape Morph next", next);
        AmbientMotion::run(
            "Shape Morph", durationMs,
            [&](float seconds, float) {
                if (seconds < settings.secondsPerTransition) return;
                const float elapsed = seconds - settings.secondsPerTransition;
                const unsigned visit =
                    unsigned(floorf(elapsed / (settings.holdSeconds + settings.secondsPerTransition)));
                while (state.visit < visit) {
                    texture = nextTexture; // Already fully visible: arrival cannot pop.
                    const TexturePlan next = PaletteUtils::getRandomStaticTexturePlan();
                    nextTexture = TextureState(next.sMode, next.palette, 0.f);
                    PaletteUtils::logTexture("Shape Morph next", next);
                    advance(state, state.visit + 1);
                }
            },
            [&](float seconds) {
                if (seconds < settings.secondsPerTransition) {
                    const float growth = Easing::smoothStep(seconds / settings.secondsPerTransition);
                    drawFrame(0, settings, state, texture, nullptr, growth);
                } else
                    drawFrame(seconds - settings.secondsPerTransition, settings, state, texture, &nextTexture);
            },
            sizeof(State) + 2 * sizeof(TextureState), 0, false);
    }
};

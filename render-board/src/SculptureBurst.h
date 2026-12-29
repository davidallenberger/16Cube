#pragma once
#include "AnimationStudySupport.h"

// The existing sculptural material, broken into independent ballistic sparks.
class SculptureBurst {
public:
    using Point = GeometryEngine::Point3;
    struct Form {
        float time = 0;
        Point center{0, 0, 0};
        static Point material(unsigned i, unsigned count) {
            const float z = 1 - 2 * (i + .5f) / count;
            const float angle = i * 2.39996323f, r = sqrtf(max(0.f, 1 - z * z));
            const float radius = GeometryEngine::StirredMaterialField::Radius;
            return {r * cosf(angle) * radius, r * sinf(angle) * radius, z * radius};
        }
        GeometryEngine::StirredMaterialField field() const {
            return GeometryEngine::StirredMaterialField(time * .48f, min(RNDR_CX, min(RNDR_CY, RNDR_CZ)) * .72f);
        }
        Point point(unsigned i, const GeometryEngine::StirredMaterialField &f, unsigned count) const {
            const auto p = f.worldPoint(material(i, count));
            return {p.x + center.x + RNDR_CX, p.y + center.y + RNDR_CY, p.z + center.z + RNDR_CZ};
        }
    };
    struct Grain {
        ParticleEngine::Motion motion;
        CRGB color;
    };
    static constexpr unsigned Count = 170; // Preserve the approved particle density.
    static constexpr unsigned MemoryBytes = Count * (sizeof(Grain) + sizeof(Point));
    static_assert(MemoryBytes <= SHARED_APP_MEMORY_BYTES, "Sculpture burst must fit the shared arena");
    struct Settings {
        float morphSeconds = 2.4f, holdSeconds = .6f;
        float minLaunchSpans = 1.1f, maxLaunchSpans = 2.f;
        float gravitySpans = .7f, dragPerSecond = .75f;
        float gatherStart = .42f, settleStart = .72f;
    };
    struct Motion {
        Settings settings;
        ParticleEngine::ParticlePool<Grain> grains;
        Point *targets;
        Form current, next;
        float phase = 0, accumulator = 0;
        bool holding = true;
        unsigned transitions = 0;
        uint32_t seed = 0x6a09e667;
        Motion() : grains(Count), targets(reinterpret_cast<Point *>(SharedAppMemory + Count * sizeof(Grain))) {
            const auto f = current.field();
            for (unsigned i = 0; i < Count; ++i) {
                auto &g = grains[i];
                g.motion.position = current.point(i, f, Count);
                targets[i] = g.motion.position;
                const auto q = Form::material(i, Count);
                g.color = PaletteUtils::fullValue(ColorFromPalette(
                    RainbowColors_p, uint8_t(lroundf(GeometryEngine::StirredMaterialField::materialHue(q))), 255,
                    LINEARBLEND));
            }
        }
        static Point add(Point a, Point b, float t = 1) { return {a.x + t * b.x, a.y + t * b.y, a.z + t * b.z}; }
        static float ease(float t) {
            t = constrain(t, 0.f, 1.f);
            return constrain(t * t * t * (t * (t * 6 - 15) + 10), 0.f, 1.f);
        }
        static Point unit(Point p) {
            const float n = sqrtf(max(.0001f, p.x * p.x + p.y * p.y + p.z * p.z));
            return {p.x / n, p.y / n, p.z / n};
        }
        float randomUnit() {
            seed ^= seed << 13;
            seed ^= seed >> 17;
            seed ^= seed << 5;
            return (seed & 0xffffff) / 16777216.f;
        }
        void begin() {
            holding = false;
            phase = 0;
            ++transitions;
            next.time = current.time + 1.8f;
            next.center = {RNDR_CX * .22f * sinf(transitions * 1.3f), RNDR_CY * .22f * cosf(transitions * .91f),
                           RNDR_CZ * .16f * sinf(transitions * .73f)};
            const auto f = next.field();
            const float span = min(RNDR_X, min(RNDR_Y, RNDR_Z)) - 1.f;
            for (unsigned i = 0; i < Count; ++i) {
                auto &g = grains[i];
                // Fireworks' spherical launch construction, with a radial bias
                // from the sculpture so every point tears outward independently.
                const float z = 2 * randomUnit() - 1, angle = 2 * float(PI) * randomUnit(),
                            r = sqrtf(max(0.f, 1 - z * z));
                const Point randomDirection{r * cosf(angle), r * sinf(angle), z};
                const auto p = g.motion.position;
                const auto radial = unit({p.x - current.center.x - RNDR_CX, p.y - current.center.y - RNDR_CY,
                                          p.z - current.center.z - RNDR_CZ});
                const auto direction =
                    unit(add({radial.x * .7f, radial.y * .7f, radial.z * .7f}, randomDirection, .65f));
                const float speed = span * (settings.minLaunchSpans +
                                            (settings.maxLaunchSpans - settings.minLaunchSpans) * randomUnit());
                g.motion.velocity = {direction.x * speed, direction.y * speed, direction.z * speed};
                targets[i] = next.point(i, f, Count);
            }
        }
        Point displayed(unsigned i) {
            if (holding) return grains[i].motion.position;
            const float settle =
                ease((phase / settings.morphSeconds - settings.settleStart) / (1 - settings.settleStart));
            return add(grains[i].motion.position, add(targets[i], grains[i].motion.position, -1), settle);
        }
        void integrate(float dt){
            phase+=dt;if(holding){if(phase>=settings.holdSeconds)begin();return;}
            const float u=phase/settings.morphSeconds,gather=ease((u-settings.gatherStart)/(1-settings.gatherStart));
            const float span=min(RNDR_X,min(RNDR_Y,RNDR_Z))-1.f;
            for(unsigned i=0;i<Count;++i){auto& g=grains[i];const auto error=add(targets[i],g.motion.position,-1);
                const Point force{error.x*75*gather-g.motion.velocity.x*12*gather,
                                  error.y*75*gather-g.motion.velocity.y*12*gather,
                                  error.z*75*gather-g.motion.velocity.z*12*gather-span*settings.gravitySpans*(1-gather)};
                ParticleEngine::advance(g.motion,dt,force,powf(settings.dragPerSecond,dt));
                ParticleEngine::resolveSide(g.motion.position.x,g.motion.velocity.x,RNDR_X,ParticleEngine::Side::Bounce,.55f,.15f);
                ParticleEngine::resolveSide(g.motion.position.y,g.motion.velocity.y,RNDR_Y,ParticleEngine::Side::Bounce,.55f,.15f);
                ParticleEngine::resolveSide(g.motion.position.z,g.motion.velocity.z,RNDR_Z,ParticleEngine::Side::Bounce,.55f,.15f);
            }
            if(phase>=settings.morphSeconds){for(unsigned i=0;i<Count;++i){auto& g=grains[i];g.motion.position=targets[i];g.motion.velocity={0,0,0};}
                current=next;holding=true;phase=0;}
        }
        void step(float dt) {
            accumulator += constrain(dt, 0.f, .1f);
            constexpr float fixed = 1.f / 180;
            while (accumulator >= fixed) {
                integrate(fixed);
                accumulator -= fixed;
            }
        }
        void draw() {
            for (unsigned i = 0; i < Count; ++i) {
                const auto &g = grains[i];
                CRGB c = g.color;
                const auto p = displayed(i);
                GeometryEngine::drawWuVoxel(lroundf(p.x * 256), lroundf(p.y * 256), lroundf(p.z * 256), c, true);
            }
        }
    };
    static void animate(uint32_t durationMs) {
        if (!SharedAppMemory) return;
        Motion motion;
        PaletteUtils::describePalette("Rainbow", 11);
        PaletteUtils::logColor("Scatter-Gather",
                               "Independent ballistic sparks / carried rainbow / 2400ms burst and gather");
        AmbientMotion::run(
            "Scatter-Gather", durationMs, [&](float, float dt) { motion.step(dt); }, [&](float) { motion.draw(); },
            sizeof(Motion), MemoryBytes, false);
    }
};

#pragma once
#include "GeometryEngine.h"
#include "AnimationStudySupport.h"

class SpringSculpture {
public:
    using Point = GeometryEngine::Point3;
    struct Settings {
        float turns = 3.f, radiusFraction = .23f, wireRadius = .24f, size = 1.f;
        float travelSeconds = .65f, compressionStiffness = 144.f, damping = 10.f;
        float restFraction = .23f, minimumFraction = .11f, gravityHeights = 1.8f;
    };
    struct Body {
        Settings settings;
        Point ends[2], velocity{0, 0, 0}, radial{1, 0, 0}, start, tailStart, supportPoint, landing;
        unsigned supportEnd = 0, supportFace = 0, targetFace = 4, seed, landings = 0, faceMask = 0;
        bool compressing = false;
        float phase = 0, time = 0, accumulator = 0, lowest = 1000;
        Body(const Settings &controls, unsigned randomSeed = 1)
            : settings(controls), seed(randomSeed ? randomSeed : 1) {
            supportFace = random() % 4;
            supportPoint = randomPoint(supportFace);
            faceMask = 1u << supportFace;
            ends[0] = supportPoint;
            ends[1] = add(ends[0], normal(supportFace), span() * .22f * settings.size);
            radial = supportFace / 2 == 0 ? Point{0, 1, 0} : Point{1, 0, 0};
            start = ends[1];
            tailStart = ends[0];
            chooseDestination();
        }
        static float span() { return min(RNDR_X, min(RNDR_Y, RNDR_Z)) - 1.f; }
        static Point add(Point a, Point b, float scale = 1) {
            return {a.x + scale * b.x, a.y + scale * b.y, a.z + scale * b.z};
        }
        static float dot(Point a, Point b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
        static Point unit(Point p) {
            const float n = sqrtf(max(.000001f, dot(p, p)));
            return {p.x / n, p.y / n, p.z / n};
        }
        static Point normal(unsigned face) {
            Point n{0, 0, 0};
            float *v[3] = {&n.x, &n.y, &n.z};
            *v[face / 2] = face % 2 ? -1.f : 1.f;
            return n;
        }
        static Point faceCenter(unsigned face) {
            Point p{RNDR_CX, RNDR_CY, RNDR_CZ};
            float *v[3] = {&p.x, &p.y, &p.z};
            const float dims[3] = {RNDR_X - 1.f, RNDR_Y - 1.f, RNDR_Z - 1.f};
            *v[face / 2] = face % 2 ? dims[face / 2] - .65f : .65f;
            return p;
        }
        unsigned random() {
            seed ^= seed << 13;
            seed ^= seed >> 17;
            seed ^= seed << 5;
            return seed;
        }
        Point randomPoint(unsigned face) {
            Point p = faceCenter(face);
            float *v[3] = {&p.x, &p.y, &p.z};
            const float sizes[3] = {RNDR_X - 1.f, RNDR_Y - 1.f, RNDR_Z - 1.f};
            for (unsigned k = 0; k < 3; ++k)
                if (k != face / 2) *v[k] = sizes[k] * (.18f + .64f * ((random() & 65535) / 65535.f));
            return p;
        }
        void chooseDestination() {
            const bool horizontal = supportFace < 4;
            float best = -1;
            Point farthest{};
            unsigned face = 0;
            for (unsigned trial = 0; trial < 48; ++trial) {
                const unsigned candidate = horizontal ? 4 + random() % 2 : random() % 4;
                const Point point = randomPoint(candidate), offset = add(point, supportPoint, -1);
                const float distance = dot(offset, offset);
                if (distance > best) {
                    best = distance;
                    farthest = point;
                    face = candidate;
                }
                if (distance >= span() * span() * .75f * .75f) {
                    landing = point;
                    targetFace = candidate;
                    return;
                }
            }
            landing = farthest;
            targetFace = face;
        }
        void beginTravel() {
            compressing = false;
            phase = 0;
            chooseDestination();
            start = ends[1 - supportEnd];
            tailStart = ends[supportEnd];
        }
        void integrate(float dt) {
            time += dt;
            phase += dt;
            if (!compressing) {
                const float u = constrain(phase / settings.travelSeconds, 0.f, 1.f), v = 1 - u;
                const Point target = landing, p1 = add(start, normal(supportFace), span() * .18f),
                            p2 = add(target, normal(targetFace), span() * .28f);
                // Both ends leave the old face. The trailing end follows the
                // leading end through flight, then compresses at the new floor.
                ends[1 - supportEnd] = {
                    v * v * v * start.x + 3 * v * v * u * p1.x + 3 * v * u * u * p2.x + u * u * u * target.x,
                    v * v * v * start.y + 3 * v * v * u * p1.y + 3 * v * u * u * p2.y + u * u * u * target.y,
                    v * v * v * start.z + 3 * v * v * u * p1.z + 3 * v * u * u * p2.z + u * u * u * target.z};
                const float follow = powf(u, 1 + 3 * settings.size), remain = 1 - follow;
                const Point tailTarget = add(target, normal(targetFace), span() * .72f * settings.size);
                const Point tailControl = add(tailStart, normal(supportFace), span() * .20f);
                const Point tailApproach = add(tailTarget, normal(targetFace), span() * .06f);
                ends[supportEnd] = {
                    remain * remain * remain * tailStart.x + 3 * remain * remain * follow * tailControl.x +
                        3 * remain * follow * follow * tailApproach.x + follow * follow * follow * tailTarget.x,
                    remain * remain * remain * tailStart.y + 3 * remain * remain * follow * tailControl.y +
                        3 * remain * follow * follow * tailApproach.y + follow * follow * follow * tailTarget.y,
                    remain * remain * remain * tailStart.z + 3 * remain * remain * follow * tailControl.z +
                        3 * remain * follow * follow * tailApproach.z + follow * follow * follow * tailTarget.z};
                const Point separation = add(ends[supportEnd], ends[1 - supportEnd], -1);
                const float distance = sqrtf(dot(separation, separation)), limit = span() * .72f * settings.size;
                if (settings.size < 1.f && distance > limit)
                    ends[supportEnd] = add(ends[1 - supportEnd], separation, limit / distance);
                if (u >= 1) {
                    supportEnd = 1 - supportEnd;
                    supportFace = targetFace;
                    supportPoint = target;
                    ends[supportEnd] = target;
                    compressing = true;
                    phase = 0;
                    lowest = 1000;
                    ++landings;
                    faceMask |= 1u << supportFace;
                    const Point impact = normal(supportFace);
                    velocity = {-impact.x * span() * 2.5f * settings.size, -impact.y * span() * 2.5f * settings.size,
                                -impact.z * span() * 2.5f * settings.size};
                }
            } else {
                Point &free = ends[1 - supportEnd];
                const Point n = normal(supportFace), offset = add(free, ends[supportEnd], -1);
                const float distance = max(.001f, sqrtf(dot(offset, offset))),
                            rest = span() * settings.restFraction * settings.size;
                const float force = -settings.compressionStiffness * (distance - rest) / distance;
                const float height = dot(offset, n);
                const Point lateral = add(offset, n, -height);
                const float gravity = (RNDR_Z - 1) * settings.gravityHeights * settings.size;
                velocity.x += (force * offset.x - 30 * lateral.x - gravity * n.x - settings.damping * velocity.x) * dt;
                velocity.y += (force * offset.y - 30 * lateral.y - gravity * n.y - settings.damping * velocity.y) * dt;
                velocity.z += (force * offset.z - 30 * lateral.z - gravity * n.z - settings.damping * velocity.z) * dt;
                free = add(free, velocity, dt);
                const float h = dot(add(free, ends[supportEnd], -1), n),
                            minimum = span() * settings.minimumFraction * settings.size;
                if (h < minimum) {
                    free = add(free, n, minimum - h);
                    const float inward = dot(velocity, n);
                    if (inward < 0) velocity = add(velocity, n, -1.55f * inward);
                }
                const float limits[3] = {RNDR_X - 1.f, RNDR_Y - 1.f, RNDR_Z - 1.f};
                float *p[3] = {&free.x, &free.y, &free.z};
                float *speed[3] = {&velocity.x, &velocity.y, &velocity.z};
                for (unsigned k = 0; k < 3; ++k) {
                    if (*p[k] < .65f) {
                        *p[k] = .65f;
                        if (*speed[k] < 0) *speed[k] *= -.45f;
                    }
                    if (*p[k] > limits[k] - .65f) {
                        *p[k] = limits[k] - .65f;
                        if (*speed[k] > 0) *speed[k] *= -.45f;
                    }
                }
                lowest = min(lowest, dot(add(free, ends[supportEnd], -1), n));
                if ((phase > .16f && lowest < rest * .85f && dot(velocity, n) > 0) || phase > .55f) beginTravel();
            }
            // Parallel transport a material radial axis; no arbitrary frame
            // reinitialization when the spring changes support or direction.
            const Point axis = unit(add(ends[1], ends[0], -1));
            Point projected = add(radial, axis, -dot(radial, axis));
            if (dot(projected, projected) < .000001f) projected = add(Point{0, 1, 0}, axis, -axis.y);
            radial = unit(projected);
        }
        void step(float dt) {
            accumulator += constrain(dt, 0.f, .1f);
            constexpr float fixed = 1.f / 240;
            while (accumulator >= fixed) {
                integrate(fixed);
                accumulator -= fixed;
            }
        }
        Point bow() const {
            const Point midpoint{(ends[0].x + ends[1].x) * .5f, (ends[0].y + ends[1].y) * .5f,
                                 (ends[0].z + ends[1].z) * .5f};
            return {(RNDR_CX - midpoint.x) * .30f, (RNDR_CY - midpoint.y) * .30f, (RNDR_CZ - midpoint.z) * .30f};
        }
    };
    static unsigned colorBand(float progress) { return min(6u, unsigned(constrain(progress, 0.f, 1.f) * 7)); }
    static Point endPlane(const Body &body, unsigned end) {
        const Point axis = Body::unit(Body::add(body.ends[1], body.ends[0], -1)), p = body.ends[end];
        const float coords[3] = {p.x, p.y, p.z}, limits[3] = {RNDR_X - 1.f, RNDR_Y - 1.f, RNDR_Z - 1.f};
        float closest = 1000;
        unsigned face = 0;
        for (unsigned k = 0; k < 3; ++k) {
            if (coords[k] < closest) {
                closest = coords[k];
                face = 2 * k;
            }
            if (limits[k] - coords[k] < closest) {
                closest = limits[k] - coords[k];
                face = 2 * k + 1;
            }
        }
        Point n = Body::normal(face);
        if (Body::dot(n, axis) < 0) n = {-n.x, -n.y, -n.z};
        const float weight = constrain((2.5f - closest) / 1.5f, 0.f, 1.f);
        return Body::unit(Body::add(axis, Body::add(n, axis, -1), weight));
    }
    static void draw(const Body &body) {
        const auto material = [](float u) {
            return ColorFromPalette(RainbowColors_p, uint8_t(colorBand(u) * 256 / 7), 255, LINEARBLEND);
        };
        GeometryEngine::drawBentCoiledSpring(body.ends[0], body.ends[1], body.radial, body.bow(),
                                             Body::span() * body.settings.radiusFraction * body.settings.size,
                                             body.settings.turns, body.settings.wireRadius, material, endPlane(body, 0),
                                             endPlane(body, 1));
    }
    static void animate(uint32_t durationMs) {
        Body body(Settings{}, random16());
        PaletteUtils::describePalette("Rainbow", 11);
        PaletteUtils::logColor("Spring Sculpture", "Distant routes / equal wire-color lengths");
        AmbientMotion::run(
            "Spring Sculpture", durationMs, [&](float, float dt) { body.step(dt); }, [&](float) { draw(body); },
            sizeof(body), 0, false);
    }
};

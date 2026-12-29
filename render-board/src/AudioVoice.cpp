// Audio cards that follow the singer: Voice Fountain and Syllable Sparks.
#include "Audio.h"
#include "AudioCards.h"
#include "TestDemo.h"

using namespace AudioCards;

// Both need the command board's voice level and syllable count;
// with "voice off" the voice parts stay at rest and only the beat parts play.
namespace {
    // New syllables since the last frame (the count wraps at 256).
    struct SyllableCounter {
        bool seen = false;
        uint8_t last = 0;
        uint32_t total = 0;
        unsigned update(const RemoteInputs::AudioFrame &audio) {
            if (!seen) {
                last = audio.syllableCount;
                seen = true;
            }
            const unsigned fresh = uint8_t(audio.syllableCount - last);
            last = audio.syllableCount;
            total += fresh;
            return fresh;
        }
    };
    float tempoBeatSeconds(const RemoteInputs::AudioFrame &audio) {
        const float bpm = audio.bpm > 0.0f ? fminf(200.0f, fmaxf(60.0f, audio.bpm)) : 120.0f;
        return 60.0f / bpm;
    }
}

// Voice Fountain: two performers. The beat sends a crisp ring across the
// floor pool (one palette color); the voice raises a fountain in the middle
// (a 2x2 column of the opposite color whose height springs to 1 + 13 x
// voice in ~0.3 s); each syllable throws two droplets from its top that arc
// out and fall back on the tempo's gravity (about a beat), splashing a light
// where they land. No voice: a stub of a fountain and the beat's rings.
void Audio::voiceFountain() {
    const char *const name = "Voice Fountain";
    const CRGBPalette16 palette = PaletteUtils::getRandomPalette(false);
    PaletteUtils::logPalette(name);
    PaletteName paletteName;
    paletteName.note();
    const uint8_t base = uint8_t(random(256));
    const CRGB pool = paletteColor(palette, base);
    const CRGB water = paletteColor(palette, uint8_t(base + 128));
    const CRGB spray = crossfade(water, CRGB(255, 255, 255), 0.4f);
    struct Droplet {
        float x, y, z, vx, vy, vz;
        bool live;
    };
    struct Splash {
        int x, y;
        float age;
        bool live;
    };
    constexpr int MaxDrops = 24;
    Droplet drops[MaxDrops] = {};
    Splash splashes[MaxDrops] = {};
    BeatCounter clock;
    SyllableCounter syllables;
    uint32_t lastMs = millis();
    float height = 1.0f, heightSpeed = 0.0f, ring = -1.0f;
    uint32_t rings = 0;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const bool playing = audio.volumeSm > 2;
        const float beatSeconds = tempoBeatSeconds(audio);
        if (clock.tick && playing) {
            ring = 0.0f;
            ++rings;
        }
        if (ring >= 0.0f) {
            ring += seconds / beatSeconds;
            if (ring > 0.9f) ring = -1.0f;
        }
        // Critically damped spring toward the voice's height.
        const float voice = playing ? audio.voiceLevel() : 0.0f;
        const float target = 1.0f + 13.0f * smoothStep((voice - 0.25f) / 0.6f);
        constexpr float omega = 12.0f;
        heightSpeed += (omega * omega * (target - height) - 2.0f * omega * heightSpeed) * seconds;
        height = constrain(height + heightSpeed * seconds, 0.5f, float(RNDR_Z - 1));
        // Syllables throw droplets from the top of the fountain.
        const float gravity = 16.0f / (beatSeconds * beatSeconds);
        const unsigned fresh = min(3u, syllables.update(audio));
        for (unsigned s = 0; s < fresh * 2; ++s) {
            for (Droplet &d : drops) {
                if (d.live) continue;
                const float heading = random(628) / 100.0f, speed = 6.0f + random(60) / 10.0f;
                d = {RNDR_CX, RNDR_CY, height, speed * cosf(heading), speed * sinf(heading),
                     2.0f + random(40) / 10.0f, true};
                break;
            }
        }
        int flying = 0;
        for (Droplet &d : drops) {
            if (!d.live) continue;
            d.vz -= gravity * seconds;
            d.x += d.vx * seconds;
            d.y += d.vy * seconds;
            d.z += d.vz * seconds;
            if (d.x < 0.0f || d.x > RNDR_X - 1.0f) {
                d.x = constrain(d.x, 0.0f, RNDR_X - 1.0f);
                d.vx = 0.0f;
            }
            if (d.y < 0.0f || d.y > RNDR_Y - 1.0f) {
                d.y = constrain(d.y, 0.0f, RNDR_Y - 1.0f);
                d.vy = 0.0f;
            }
            if (d.z <= 0.0f) {
                d.live = false;
                for (Splash &s : splashes) {
                    if (s.live) continue;
                    s = {int(lroundf(d.x)), int(lroundf(d.y)), 0.0f, true};
                    break;
                }
            } else {
                ++flying;
            }
        }
        clearAll();
        if (ring >= 0.0f) {
            const float radius = ring / 0.9f * 11.0f;
            const float light = 1.0f - 0.6f * ring / 0.9f;
            for (int x = 0; x < RNDR_X; ++x)
                for (int y = 0; y < RNDR_Y; ++y) {
                    const float d = hypotf(x - RNDR_CX, y - RNDR_CY);
                    if (fabsf(d - radius) < 0.5f) plot(x, y, 0, scaled(pool, light));
                }
        }
        for (Splash &s : splashes) {
            if (!s.live) continue;
            s.age += seconds;
            if (s.age >= 0.25f) s.live = false;
            else plot(s.x, s.y, 0, scaled(spray, 1.0f - s.age / 0.25f));
        }
        const int top = int(lroundf(height));
        for (int z = 0; z <= top; ++z)
            for (int dx = 0; dx < 2; ++dx)
                for (int dy = 0; dy < 2; ++dy) plot(RNDR_X / 2 - 1 + dx, RNDR_Y / 2 - 1 + dy, z, water);
        for (const Droplet &d : drops)
            if (d.live) plot(int(lroundf(d.x)), int(lroundf(d.y)), int(lroundf(d.z)), spray);
        char detail[176];
        snprintf(detail, sizeof(detail),
                 "%s palette=%s pool=%u water=%u voice=%.0f%% height=%.1f syllables=%lu drops=%d rings=%lu",
                 name, paletteName.text, unsigned(base), unsigned(uint8_t(base + 128)), double(voice * 100.0f),
                 double(height), (unsigned long)syllables.total, flying, (unsigned long)rings);
        debug(audio, detail);
        showCube();
    }
}

// Syllable Sparks: a ring at mid height (the mouth) turns slowly, swells
// with the voice (radius 2.5 -> 5.5) and kicks out 1.5 lights on every beat
// (no dead beats). Each syllable fires a spark (two when the voice is
// strong) from the ring, outward and a little up, slowing with drag, a
// 3-light trail behind it, gone in ~0.9 s or at a wall. Each syllable moves
// the spark color 9 steps along the palette, so a sung line paints a run
// of colors.
void Audio::syllableSparks() {
    const char *const name = "Syllable Sparks";
    const CRGBPalette16 palette = PaletteUtils::getRandomPalette(false);
    PaletteUtils::logPalette(name);
    PaletteName paletteName;
    paletteName.note();
    const uint8_t base = uint8_t(random(256));
    const CRGB mouth = paletteColor(palette, base);
    struct Spark {
        float x, y, z, vx, vy, vz, age;
        CRGB color;
        bool live;
    };
    constexpr int MaxSparks = 32;
    Spark sparks[MaxSparks] = {};
    BeatCounter clock;
    SyllableCounter syllables;
    uint32_t lastMs = millis();
    float turn = random(628) / 100.0f, kick = 0.0f, swell = 0.0f;
    const int ringZ = RNDR_Z / 2 - 1;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const bool playing = audio.volumeSm > 2;
        const float voice = playing ? audio.voiceLevel() : 0.0f;
        turn += 0.25f * seconds;
        kick *= expf(-seconds / 0.12f);
        if (clock.tick && playing) kick = 1.0f;
        swell += (smoothStep((voice - 0.25f) / 0.6f) - swell) * fminf(1.0f, seconds / 0.2f);
        const float radius = 2.5f + 3.0f * swell + 1.5f * kick;
        const unsigned fresh = min(3u, syllables.update(audio));
        for (unsigned s = 0; s < fresh; ++s) {
            const int count = voice > 0.75f ? 2 : 1;
            const uint8_t index = uint8_t(base + 128 + 9 * (syllables.total - fresh + s));
            for (int c = 0; c < count; ++c) {
                for (Spark &k : sparks) {
                    if (k.live) continue;
                    const float a = random(628) / 100.0f;
                    const float speed = 9.0f + random(40) / 10.0f;
                    k = {RNDR_CX + radius * cosf(a), RNDR_CY + radius * sinf(a), float(ringZ), speed * cosf(a),
                         speed * sinf(a), 1.5f + random(30) / 10.0f, 0.0f, paletteColor(palette, index), true};
                    break;
                }
            }
        }
        clearAll();
        // The ring: one light per step around it, crisp.
        const int steps = max(12, int(TwoPi * radius * 1.5f));
        for (int i = 0; i < steps; ++i) {
            const float a = turn + TwoPi * i / steps;
            plot(int(lroundf(RNDR_CX + radius * cosf(a))), int(lroundf(RNDR_CY + radius * sinf(a))), ringZ, mouth);
        }
        int live = 0;
        const float drag = expf(-seconds / 0.35f);
        for (Spark &k : sparks) {
            if (!k.live) continue;
            k.age += seconds;
            k.vx *= drag;
            k.vy *= drag;
            k.vz *= drag;
            k.x += k.vx * seconds;
            k.y += k.vy * seconds;
            k.z += k.vz * seconds;
            if (k.age > 0.9f || k.x < -0.5f || k.y < -0.5f || k.z < -0.5f || k.x > RNDR_X - 0.5f ||
                k.y > RNDR_Y - 0.5f || k.z > RNDR_Z - 0.5f) {
                k.live = false;
                continue;
            }
            ++live;
            const float fade = 1.0f - k.age / 0.9f;
            const float speed = sqrtf(k.vx * k.vx + k.vy * k.vy + k.vz * k.vz);
            const float ux = speed > 0.01f ? k.vx / speed : 0.0f, uy = speed > 0.01f ? k.vy / speed : 0.0f,
                        uz = speed > 0.01f ? k.vz / speed : 0.0f;
            static const float trail[4] = {1.0f, 0.6f, 0.35f, 0.2f};
            for (int t = 3; t >= 0; --t)
                plot(int(lroundf(k.x - ux * t)), int(lroundf(k.y - uy * t)), int(lroundf(k.z - uz * t)),
                     scaled(k.color, fade * trail[t]));
        }
        char detail[176];
        snprintf(detail, sizeof(detail),
                 "%s palette=%s mouth=%u sparks from %u by 9 voice=%.0f%% radius=%.1f syllables=%lu live=%d", name,
                 paletteName.text, unsigned(base), unsigned(uint8_t(base + 128)), double(voice * 100.0f),
                 double(radius), (unsigned long)syllables.total, live);
        debug(audio, detail);
        showCube();
    }
}

// Host test for AudioFeatures (song intensity and per-group presence).
// Synthetic per-hop inputs, no FFT: checks the contract the renderer and the
// protocol rely on. The tuning evidence (real songs) is in
// docs/history/AUDIO_ROUTINE_REVIEW.md, "Song intensity and presence (2026-11-29)".
#include "AudioFeatures.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

static int failures = 0;
#define CHECK(cond, ...)                                                   \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d: %s: ", __FILE__, __LINE__, #cond);    \
            std::printf(__VA_ARGS__);                                      \
            std::printf("\n");                                             \
            ++failures;                                                    \
        }                                                                  \
    } while (0)

static const float dt = AudioAnalysis::HopSeconds;

struct Synth {
    uint32_t seed = 12345;
    double t = 0.0;
    float note[16];
    double nextNote = 0.0;
    unsigned band = 0;
    float uniform() {
        seed = seed * 1664525u + 1013904223u;
        return (seed >> 8) / 16777216.0f * 2.0f - 1.0f;
    }
    // Per band: +/-1 dB per hop, plus +/-4 dB that changes every 0.25 s
    // (notes and chords). A perfectly uniform spectrum is not music.
    float jitter() {
        if (band == 0 && t >= nextNote) {
            for (float &n : note) n = std::pow(10.0f, 4.0f * uniform() / 20.0f);
            nextNote = t + 0.25;
        }
        const float n = note[band];
        band = (band + 1) % 16;
        return n * (1.0f + 0.12f * uniform());
    }
};

enum Section { Drop, Breakdown };

// One hop of a simple four-on-the-floor track. A drop has kicks and bass,
// hits in the low and mid groups and a full spectrum; a breakdown keeps only
// a pad (bass -20 dB, no kicks or hits) and is 6 dB quieter overall.
static uint8_t makeHop(Synth &s, Section section, float gain, float *bands, float &rms) {
    const double beat = 0.47;
    const double inBeat = std::fmod(s.t, beat);
    const bool kick = section == Drop && inBeat < 0.05;
    uint8_t hits = 0;
    if (section == Drop && inBeat < dt) hits |= 1u;                          // Kick.
    if (section == Drop && std::fmod(s.t + beat / 2, beat) < dt) hits |= 2u; // Snare/clap.
    float power = 0.0f;
    for (unsigned b = 0; b < 16; ++b) {
        float level = 0.01f * std::pow(10.0f, -0.5f * b / 20.0f);
        if (b <= 3) level *= section == Drop ? (kick ? 6.0f : 2.0f) : 0.1f;
        else if (section == Breakdown) level *= 0.5f;
        bands[b] = level * gain * s.jitter();
        power += bands[b] * bands[b];
    }
    rms = std::sqrt(power);
    s.t += dt;
    return hits;
}

static float run(AudioFeatures &f, Synth &s, Section section, float gain, double seconds,
                 float *minimum = nullptr, float *maximum = nullptr, double *atFull = nullptr) {
    float bands[16], rms;
    const float tonality[3] = {0.5f, 0.75f, 0.7f};
    const unsigned hops = unsigned(seconds / dt);
    float lo = 1.0f, hi = 0.0f;
    unsigned full = 0;
    for (unsigned i = 0; i < hops; ++i) {
        const uint8_t hits = makeHop(s, section, gain, bands, rms);
        const float v = f.process(bands, tonality, rms, true, hits, dt).intensity;
        lo = std::fmin(lo, v);
        hi = std::fmax(hi, v);
        full += v >= 0.98f;
    }
    if (minimum) *minimum = lo;
    if (maximum) *maximum = hi;
    if (atFull) *atFull = double(full) / hops;
    return f.latest().intensity;
}

static void silence(AudioFeatures &f, double seconds) {
    const float bands[16] = {};
    for (unsigned i = 0; i < unsigned(seconds / dt); ++i) f.process(bands, nullptr, 0.0f, false, 0, dt);
}

static void testIntensity() {
    // Silence before any music: 0.
    {
        AudioFeatures f;
        silence(f, 2.0);
        CHECK(f.latest().intensity == 0.0f, "%.3f", f.latest().intensity);
    }
    // Drop -> breakdown -> drop.
    AudioFeatures f;
    Synth s;
    double atFull = 0;
    const float drop = run(f, s, Drop, 1.0f, 60.0, nullptr, nullptr, &atFull);
    CHECK(drop > 0.55f && drop < 0.98f, "drop %.3f", drop);
    CHECK(atFull < 0.10, "at full %.0f%% of a steady drop", 100 * atFull);
    float breakdownMin;
    const float breakdown = run(f, s, Breakdown, 1.0f, 30.0, &breakdownMin);
    const float breakdownMove = drop - breakdown;
    CHECK(breakdownMove > 0.3f, "drop %.3f breakdown %.3f", drop, breakdown);
    // The next drop comes back at least as big (the memory sank a little in
    // the breakdown), then settles back to where the first one sat.
    const float back = run(f, s, Drop, 1.0f, 20.0);
    CHECK(back > drop - 0.05f && back - breakdown > 0.3f, "second drop %.3f vs first %.3f", back, drop);
    const float settled = run(f, s, Drop, 1.0f, 90.0);
    CHECK(std::fabs(settled - drop) < 0.15f, "settled %.3f vs first %.3f", settled, drop);

    // A -10 dB volume step inside a drop moves intensity less than a breakdown.
    {
        AudioFeatures g;
        Synth t;
        const float before = run(g, t, Drop, 1.0f, 60.0);
        float stepMin;
        run(g, t, Drop, 0.316f, 30.0, &stepMin);
        const float stepMove = before - stepMin;
        CHECK(stepMove < 0.5f * breakdownMove, "step moved %.3f, breakdown %.3f", stepMove, breakdownMove);
    }

    // Silence: hold through a short gate dropout, then fall to 0.
    const float held = f.latest().intensity;
    silence(f, 0.3);
    CHECK(f.latest().intensity == held, "short dropout %.3f -> %.3f", held, f.latest().intensity);
    silence(f, 3.0);
    CHECK(f.latest().intensity < 0.02f, "after 3 s silence %.3f", f.latest().intensity);
    for (float p : f.latest().presence) CHECK(p < 0.02f, "presence after silence %.3f", p);

    // A new song after a long gap starts a new memory: 20 dB quieter reads the same.
    {
        AudioFeatures a, b;
        Synth sa, sb;
        const float loud = run(a, sa, Drop, 1.0f, 30.0);
        run(b, sb, Drop, 1.0f, 30.0);
        silence(b, 6.0);  // > forgetSeconds
        sb.t = 0.0;
        const float quiet = run(b, sb, Drop, 0.1f, 30.0);
        CHECK(std::fabs(quiet - loud) < 0.1f, "new song at -20 dB %.3f vs %.3f", quiet, loud);
    }

    // reset() keeps settings.
    {
        AudioFeatures g;
        g.settings.gain = 1.25f;
        Synth t;
        run(g, t, Drop, 1.0f, 5.0);
        g.reset();
        CHECK(g.settings.gain == 1.25f && g.latest().intensity == 0.0f, "reset");
    }
}

static void testTonality() {
    float magnitudes[256];
    float out[3];
    for (float &m : magnitudes) m = 1.0f;
    AudioFeatures::groupTonality(magnitudes, nullptr, out);
    for (float v : out) CHECK(v < 0.01f, "flat spectrum tonality %.3f", v);
    for (float &m : magnitudes) m = 1.0e-3f;
    magnitudes[10] = magnitudes[20] = magnitudes[30] = 1.0f;     // Mid group: slots 5-41.
    magnitudes[100] = magnitudes[150] = 1.0f;                    // High group: slots 42-255.
    AudioFeatures::groupTonality(magnitudes, nullptr, out);
    CHECK(out[1] > 0.9f && out[2] > 0.9f, "peaky spectrum tonality mid %.3f high %.3f", out[1], out[2]);
    // A band gain that is uniform inside a group does not change it.
    float gain[16];
    for (unsigned b = 0; b < 16; ++b) gain[b] = b < 4 ? 1.0f : (b < 11 ? 3.0f : 10.0f);
    float scaled[3];
    AudioFeatures::groupTonality(magnitudes, gain, scaled);
    CHECK(std::fabs(scaled[1] - out[1]) < 1e-3f, "uniform gain %.4f vs %.4f", scaled[1], out[1]);
}

// Mid-group presence for a steady pad, a side-chained (pumping) pad and dry
// drums. `tonal` is the mid tonality input (pads are pitched, drums are
// not); negative passes no tonality (sustain cue only).
static float midPresence(int kind, float tonal) {
    AudioFeatures f;
    const float tonality[3] = {0.5f, tonal, 0.7f};
    float bands[16];
    Synth s;
    for (unsigned i = 0; i < unsigned(8.0 / dt); ++i) {
        const double inBeat = std::fmod(s.t, 0.47);
        float mid;
        if (kind == 0) mid = 0.01f;                                   // Pad.
        else if (kind == 1) mid = inBeat < 0.06 ? 0.0025f : 0.01f;    // Pad ducked 12 dB per beat.
        else mid = 0.01f * std::exp(-float(inBeat) / 0.03f) + 1e-5f;  // Drum hits.
        for (unsigned b = 0; b < 16; ++b) bands[b] = (b >= 4 && b <= 10 ? mid : 0.003f) * s.jitter();
        f.process(bands, tonal < 0.0f ? nullptr : tonality, 0.02f, true, 0, dt);
        s.t += dt;
    }
    return f.latest().presence[1];
}

static void testPresence() {
    const float pad = midPresence(0, 0.9f);
    const float pumping = midPresence(1, 0.9f);
    const float drums = midPresence(2, 0.6f);
    CHECK(pad > 0.8f, "pad %.3f", pad);
    CHECK(pumping > 0.6f, "side-chained pad %.3f", pumping);
    CHECK(drums < 0.15f, "drums %.3f", drums);
    // The sustain cue alone (no tonality input) still separates them.
    const float padSustain = midPresence(0, -1.0f);
    const float drumSustain = midPresence(2, -1.0f);
    CHECK(padSustain > 0.8f && drumSustain < 0.15f, "sustain only: pad %.3f drums %.3f", padSustain,
          drumSustain);
}

// A song starts at the typical intensity (not rising from 0), and a short
// gap returns to where the song was (render section scale, 2026-11-29).
static void testIntensityStart() {
    AudioFeatures f;
    float bands[16];
    for (float &b : bands) b = 0.01f;
    const float hop = 256.0f / 31250.0f;
    f.process(bands, nullptr, 0.01f, true, 0, hop);
    if (std::fabs(f.latest().intensity - f.settings.offset) > 0.05f) {
        std::printf("FAIL: song start intensity %.2f, expected about %.2f\n", f.latest().intensity, f.settings.offset);
        ++failures;
    }
    for (int i = 0; i < 2000; ++i) f.process(bands, nullptr, 0.01f, true, 0, hop);
    const float before = f.latest().intensity;
    for (int i = 0; i < int(1.5f / hop); ++i) f.process(bands, nullptr, 0.0f, false, 0, hop);
    f.process(bands, nullptr, 0.01f, true, 0, hop);
    if (f.latest().intensity < before - 0.05f) {
        std::printf("FAIL: after a 1.5 s gap intensity %.2f, before %.2f\n", f.latest().intensity, before);
        ++failures;
    }
}

int main() {
    testIntensityStart();
    testIntensity();
    testTonality();
    testPresence();
    if (failures) {
        std::printf("%d audio feature check(s) failed\n", failures);
        return 1;
    }
    std::puts("Audio feature tests passed: silence, drop vs breakdown, volume step, no pegging, "
              "new-song memory, tonality, pad vs side-chained pad vs drums.");
}

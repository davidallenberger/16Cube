// Runs Cube Light's real wavy-sheet pattern (MIT, Peter Organisciak) on a song
// the way its browser simulator hears a tab: WebAudio-style 1024 FFT at 48 kHz,
// audio.js band/level analysis, firmware BeatDetector, 60 frames per second.
// Usage: cl_run song_48k_f32.raw out_frames.bin out_inputs.csv [key=value ...]
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "cube_audio.h"
#include "cube_pattern.h"
using namespace cube;

static void fft(std::vector<std::complex<double>> &a) {
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        const double ang = -2 * M_PI / len;
        const std::complex<double> wl(cos(ang), sin(ang));
        for (size_t i = 0; i < n; i += len) {
            std::complex<double> w(1);
            for (size_t j = 0; j < len / 2; ++j) {
                auto u = a[i + j], v = a[i + j + len / 2] * w;
                a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl;
            }
        }
    }
}

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage\n"); return 1; }
    FILE *f = fopen(argv[1], "rb");
    std::vector<float> pcm;
    float buf[4096]; size_t got;
    while ((got = fread(buf, 4, 4096, f)) > 0) pcm.insert(pcm.end(), buf, buf + got);
    fclose(f);
    Params params;
    for (int i = 4; i < argc; ++i) {
        std::string kv = argv[i]; auto eq = kv.find('=');
        std::string k = kv.substr(0, eq), v = kv.substr(eq + 1);
        if (v == "true") params.setBool(k.c_str(), true);
        else if (v == "false") params.setBool(k.c_str(), false);
        else { char *end; float x = strtof(v.c_str(), &end); if (*end == 0) params.setNum(k.c_str(), x); else params.setStr(k.c_str(), v.c_str()); }
    }
    const Pattern *pat = findPattern("wavy-sheet");
    Geometry geo; AudioFrame audio; uint8_t leds[NUM_LEDS * 3];
    PatternCtx ctx{leds, &geo, 0, 0, &audio, &params};
    pat->init(ctx);
    BeatDetector beat;
    const int N = 1024, SR = 48000; const double fps = 60;
    const double PEAK_DECAY = 0.9995, ATTACK = 0.55, RELEASE = 0.10;
    double bandPeak[8], bandFloor[8], bandOut[8] = {}, levelPeak = 0.01, levelOut = 0;
    for (int b = 0; b < 8; ++b) { bandPeak[b] = 1; bandFloor[b] = 1e9; }
    std::vector<double> win(N);
    for (int n = 0; n < N; ++n) win[n] = 0.42 - 0.5 * cos(2 * M_PI * n / N) + 0.08 * cos(4 * M_PI * n / N);
    FILE *fo = fopen(argv[2], "wb"), *fc = fopen(argv[3], "w");
    fprintf(fc, "t,level,b0,b1,b2,b3,b4,b5,b6,b7,bass,beat,bpm\n");
    const int frames = int(pcm.size() / double(SR) * fps);
    std::vector<std::vector<float>> forced;
    if (getenv("INPUTS")) {
        FILE *fi = fopen(getenv("INPUTS"), "r"); char line[512];
        fgets(line, sizeof line, fi);
        while (fgets(line, sizeof line, fi)) { std::vector<float> v; char *p = line; for (int k = 0; k < 10; ++k) { v.push_back(strtof(p, &p)); if (*p == ',') ++p; } forced.push_back(v); }
        fclose(fi);
    }
    for (int i = 0; i < frames; ++i) {
        const double now = i / fps; const long end = long(now * SR);
        std::vector<std::complex<double>> x(N); double sumSq = 0;
        for (int n = 0; n < N; ++n) {
            const long k = end - N + n; const double s = k >= 0 && k < (long)pcm.size() ? pcm[k] : 0;
            sumSq += s * s; x[n] = s * win[n];
        }
        fft(x);
        const double rms = sqrt(sumSq / N) * 32768, knee = 30;
        const double gate = fmin(1, fmax(0, (rms - knee) / (knee + 1e-3)));
        double bassTarget = 0;
        for (int b = 0; b < 8; ++b) {
            const int lo = 1 << b, hi = std::min(N / 2, 1 << (b + 1));
            double acc = 0;
            for (int k = lo; k < hi; ++k) acc += std::abs(x[k]) / N * 32768;
            const double mag = acc / (hi - lo);
            bandFloor[b] = mag < bandFloor[b] ? mag : bandFloor[b] * 1.002 + 0.05;
            bandPeak[b] = fmax(mag, fmax(bandPeak[b] * PEAK_DECAY, bandFloor[b] + 1));
            const double norm = fmin(1, fmax(0, (mag - bandFloor[b]) / (bandPeak[b] - bandFloor[b] + 1e-3)));
            const double target = norm * gate;
            if (b == 0) bassTarget = target;
            bandOut[b] += (target - bandOut[b]) * (target > bandOut[b] ? ATTACK : RELEASE);
        }
        levelPeak = fmax(rms, levelPeak * PEAK_DECAY);
        const double lt = fmin(1, rms / levelPeak) * gate;
        levelOut += (lt - levelOut) * (lt > levelOut ? ATTACK : RELEASE);
        const uint32_t ms = uint32_t(now * 1000);
        beat.onFrame(float(bassTarget), ms);
        beat.decay(float(1 / fps));
        audio.level = float(levelOut);
        for (int b = 0; b < 8; ++b) audio.bands[b] = float(bandOut[b]);
        audio.beat = beat.envelope(); audio.bpm = beat.bpm(ms);
        if (!forced.empty()) { const auto &v = forced[std::min<size_t>(i, forced.size() - 1)];
            audio.level = v[0]; for (int b = 0; b < 8; ++b) audio.bands[b] = v[1 + b]; audio.beat = v[9]; }
        if (getenv("THICK_PINGPONG")) { // Wavy base preset mod: 0.4 <-> 1.5 at 0.2/s
            const double ph = fmod(now * 0.2 / 1.1, 2.0), tri = ph < 1 ? ph : 2 - ph;
            params.setNum("thickness", float(0.4 + 1.1 * tri));
        }
        ctx.t = float(now); ctx.dt = float(1 / fps);
        pat->render(ctx);
        uint8_t grid[NUM_LEDS * 3];
        for (int z = 0; z < CUBE_N; ++z) for (int y = 0; y < CUBE_N; ++y) for (int xx = 0; xx < CUBE_N; ++xx)
            memcpy(grid + ((xx * CUBE_N + y) * CUBE_N + z) * 3, leds + geo.idx(xx, y, z) * 3, 3);
        fwrite(grid, 1, sizeof(grid), fo);
        fprintf(fc, "%.4f,%.4f", now, audio.level);
        for (int b = 0; b < 8; ++b) fprintf(fc, ",%.4f", audio.bands[b]);
        fprintf(fc, ",%.4f,%.4f,%.1f\n", bassTarget, audio.beat, audio.bpm);
    }
    fclose(fo); fclose(fc);
    printf("%d frames\n", frames);
}

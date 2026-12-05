#pragma once

#include "CubeCore.h"
#include "TextureEngine.h"
#include "UARTReceiver.h"
#include "BpmRenderer.h"

namespace AudioLayouts {
    // Top view, row-major tile indices. Each successive pair moves clockwise
    // on opposing paths, then turns inward to the central four tiles.
    constexpr uint8_t orbitInwardTiles[16] = {0, 15, 1, 14, 2, 13, 3, 12,
                                             7, 8, 11, 4, 10, 5, 9, 6};

    inline float inwardCoordinate(int block, int column, int extent, int blocksPerAxis = 4) {
        const int first = block * extent / blocksPerAxis;
        const int width = (block + 1) * extent / blocksPerAxis - first;
        const int columnsPerBlock = 16 / blocksPerAxis;
        return first + float(column * (width - 1)) / (columnsPerBlock - 1);
    }
}

// Static animation collection, like Streamers and Surfaces. Callers do not
// need to construct an Audio object.
// Future volume/frequency/kick routines can be added as independent methods.
class Audio {
  public:
    enum class PuddleShape { Horizontal, Vertical, Cube };

    // Render-task-owned controls. Calibrate source gains on the command board;
    // tune these for artistic response without changing that calibration.
    struct Controls {
        float puddlesSensitivity = 1.0f;    // Volume-to-size response.
        float peakAttackSensitivity = 2.5f; // General event admission for Puddle Peak.
        uint16_t checkerBeatsPerCycle = 1;  // 1 = every beat, 2 = half tempo, 4 = quarter tempo.
        float bpmSensitivity = 1.0f;        // Brightness response; timing uses the shared beat clock.
        float cornerBurstGain = 2.7f; // VolumeSm ~94 reaches the attached cap (tuned on NEW, 3 songs: cap 4-6%).
        float surroundGeqGain = 2.1f;     // Shared lift and frequency bar gain (owner: 0.7x of 3.0, 2026-11-20).
        float surroundGeqBassGain = 2.5f; // Center sphere radius gain.
        float particleGeqGain = 3.0f;      // FFT gain for PS GEQ's launch speed and rate.
        float particleGeqBrightness = 2.5f; // Boost particle light before the spatial blend.
        bool spectrumCompensationEnabled = true; // Display compensation for spectrum-driven effects.
        uint8_t frequencyPlanesLevelForFullArea = 110; // NEW, 3 songs: worst band full <~10%.
        uint8_t frequencyShapesLevelForFullSize = 110; // NEW, 3 songs: worst band full <~10%.
        uint8_t plasmoidIntensity = 85;     // WLED's # of pixels setting (128 = cutoff 2 x VolumeSm). 85: ~half lit typical, full ~1%.
        uint8_t driftRoseVolumeForFullReach = 100; // VolumeSm where the rose reaches its full radius (full reach ~3%).
        uint8_t bouncingBallsVolumeForFullHeight = 100; // VolumeSm where a hop reaches the ceiling (~5% of hops).
        uint8_t fireVolumeForFullFuel = 100; // VolumeSm where Fire Audio burns at full size.
        uint8_t shapeVolumeForFullCube = 100; // VolumeSm where the corner cubes reach full size (~3% at max).
        bool midrangeBoostEnabled = true; // Shared by audio Julia, Waverly and Drift Rose.
        float midrangeBoostGain = 3.75f / 14.4f;   // Maximum lift in normalized effect drive.
        float juliaSensitivity = 2.025f;   // Tuned 2.5 on NEW (3 songs), then -10% twice by eye (owner, 2026-11-20).
        // <1 boosts quiet levels; >1 favors louder levels. 0.6 straightens the
        // fractal's lit volume against loudness (measured in render_replay:
        // lit 41%..79% bends upward, so linear closure hid quiet changes).
        float juliaVolumeGamma = 0.6f;
        uint32_t juliaAttackMs = 100;      // Geometry smoothing time constant on volume rises; 0 bypasses.
        uint32_t juliaReleaseMs = 220;     // Geometry smoothing time constant on falls; 0 bypasses.
        uint32_t juliaStepMs = 40;         // Drawing interval; color timing stays in milliseconds.
        // Music Sheet: one lever on every sound term (volume, bass, mid,
        // treble, beat); the steady wave flow and spin are unchanged. 1.0 =
        // Cube Light's Wavy base; ~3 approaches its default sheet's activity.
        float musicSheetSensitivity = 1.25f; // Owner, 2026-11-30 (1.5 tried first).
        float waverlySensitivity = 1.5f;    // Artistic height gain; no source calibration.
        float bouncingWaveGain = 1.5f;      // Kick height multiplier (owner, 2026-12-01: more energetic hits).
        uint32_t waverlyStepMs = 32;        // Geometry/color update interval.
        float waverlyNoiseRate = 0.12f;     // Noise-coordinate units per millisecond.
        float waverlyAttackSensitivity = 1.0f; // Shared mid/high event admission.
        float waverlyAttackReach = 0.15f;      // Maximum extra reach as a fraction of Z.
        uint32_t waverlyAttackDecayMs = 200;   // Refreshable pulse; never accumulates.
        uint8_t waverlyFade = 55;           // Fade amount per 32 ms, time-normalized.
        float attackSensitivity = 1.0f;     // Shared-event admission.
        uint8_t maxCubeEdge = 4;            // Clamped to 1..5 and cube bounds.

        // Peak BURST coverage, independent of which attacks qualify. At 1.0,
        // one hit draws roughly ordinary Puddles' current visible footprint.
        // 2.0 doubles the requested shapes; 0 disables peak spawns. Canvas and
        // shape dimensions are accounted for; work per burst remains bounded.
        float puddlePeakDensity = 1.0f;
    };
    static Controls &controls();

    // TestDemo owns playback. These methods draw effects and can also be
    // called directly for isolated development outside a managed deck.
    static void renderIcon(TextureState &texture);

    // Each invocation starts its effect state anew. In the managed audio
    // deck, TestDemo ends it on a timer/button. Direct calls are untimed;
    // CubeSystem's existing checkpoint still handles mode/source escapes.
    static void animatePuddles();

    // Event-driven variant: a bass, midrange or treble attack starts a burst
    // of shapes. Smoothed volume determines each size; density determines
    // how much of the canvas the burst populates. Detection and event
    // retention belong to the audio adapter, not to the animation.
    static void animatePuddlePeak();
    // Puddle Peak's bursts on the beat clock instead of on peaks.
    static void animatePuddleBeat();


    // Main reusable puddle loop. Call directly to supply sensitivity/geometry
    // externally, or use the playlist wrappers and controls() above.
    static void puddles(bool peakDetect, PuddleShape shape, float sensitivity = 1.0f,
                        uint8_t maxCubeEdge = 4, float peakDensity = 1.0f, bool onBeat = false);

    // One shared Waverly drawing loop. TestDemo selects audition colors;
    // effects do not own the playback cursor or the sequence of combinations.
    // Cycling column gradients use the palette along each column. Otherwise
    // shader selects a normal moving TextureState at its usual 1.0x rate.
    static void waverly(ShaderMode shader, CRGBPalette16 palette,
                        bool cyclingGradient = false, uint32_t durationMs = 0);

    static void animateJulia();
    static void animateDriftRose();
    // Audio Shapes; color changes every 8 beats. A beat-stepped tumble card
    // was tried and removed (2026-12-01; owner kept the smooth tumble).
    static void animateCylinder();
    static void animateOctahedron();
    static void animatePlasmoidMirrored();
    static void animateSurroundGEQ();
    // Trial (2026-11-29, AudioTrials.cpp): a full Box texture tied to the
    // music. Look 0 linear flow, 1 distance field, 2 tartan, 3 Hiphotic
    // (noise field removed 2026-12-01).
    static void boxMusic(uint8_t look);
    static void boxSoap(); // Audition (2026-12-03): Soap's carried dye on a musical clock.
    static void wavyBase();
    // Trial (2026-12-04): Music Sheet with a beat lurch, anti-aliased as
    // Rocking Sine Wave, at Music Sheet's own loudness and colors.
    static void musicSheetLurchSmoothCalm();
    // Trial (2026-12-04/05): calm lattice below ~100 BPM; above, 4 beats of lattice flips, then
    // 4 of a guest card (Cube Division, Tetra Division or Rotating Planes) each phrase.
    static void lattice();
    // Shared audio state for the audio deck (AudioTrials.cpp); called every
    // frame from TestDemo::audioRoutineRunning.
    static void keepAudioState();
    // 1 -> 8 -> 27 wireframe boxes pulsing per beat, 8 beats each, static
    // Spatial Gradient colors (AudioTrials.cpp).
    static void cubeDivision();
    static void cubeDivision(bool fullValue); // Palette colors at full value.
    // Crystal made, then its 8 corner tetrahedra, then unmade in reverse,
    // one step per beat, with white pulses (2026-12-01).
    static void crystal();
    // Cube Light ports (2026-12-01, AudioTrials.cpp): tv-static's "static
    // cartoons" preset, and the owner's Rain driven by Cube Light's rain.
    static void staticCartoons();
    static void audioRain();
    // Cube Light's rotating-planes at its defaults (trial, 2026-12-01).
    static void rotatingPlanes();
    // Standing-wave pools in two colors swapping on the beat; the wave steps
    // to its next mode every 8 beats (2026-12-01; was "Singing Cube 2").
    static void cymatics();
    static void tetraDivision(); // Tetra Division Beat (audition 2026-12-03).
    // Complete (2026-12-02; colors 2026-12-04): a tumbling ball tiled 4x4
    // per face whose groups rise as columns in turn on the beat (after
    // Synesthesia's HEXOplanet), under a tumbling texture; a rising tile
    // turns one held Rainbow color.
    static void tilePlanet();
    // Rotating Planes' audio scheme (loudness speeds a musical clock, each
    // beat kicks it, loudness fattens the arms) on Vector Arms and Pinwheel
    // Arms (trials, 2026-12-01; the originals are unchanged).
    static void vectorArms();
    // Fire Audio (complete 2026-12-03): volume is fuel, beats flare it, words lift and warm it.
    static void fireAudio();
    // Try set (2026-12-04, AudioTrials.cpp), voice cards on protocol v8:
    // a fountain the voice raises, syllables spraying droplets, beats rippling
    // the pool; and sparks flying from a ring at each syllable.
    static void voiceFountain();
    static void syllableSparks();
    static void animateFunkyPlank();
    static void animateFrequencyPlanes();
    static void frequencyPlanes(bool discs);
    static void frequencyCubes();
    static void frequencyCubes(bool inward); // From the 8 outer corners inward.
    enum class FreqwaveShape { WireframeBox, Sphere };
    static void freqwave(FreqwaveShape shape);
    static void animateInwardGEQ();
    enum class BouncingBallsPattern { Clockwise, OrbitInward };
    static void bouncingBalls(BouncingBallsPattern pattern);
    // Trial (2026-12-01, AudioTrials.cpp): the whole floor kicked up every
    // 2 beats by a flowing wave, then gravity (no bounce).
    static void bouncingWave();
    // Air Dancer (2026-12-03, AudioTrials.cpp): 6 inflatable tube men in a
    // floor ring on Verlet physics, puffed every 2 beats; Pinwheel's colors.
    static void airDancer();
    static void animateParticleGeqClusters();
    static void animateParticleGeqTiles();
    static void animateParticleGeqPairedBands();
    // Eight band hoses spraying outward from the center (new audition).
    static bool displaySpectrum(const RemoteInputs::AudioFrame& audio, uint8_t (&bins)[16]);
    static void animateCornerBurst();
    static void animateCornerBurstSphere();
    static void animateCornerBurstBox();
    // Shape 0 plane, 1 sphere, 2 box.
    static void cornerBurst(uint8_t shape);

    static void animateBpmSphere();
    static void animateBpmCheckerboard();
    static void animateBpmDiagonal();
    static void animateBpmHelix();
    // Single-dimension diagnostic: a fixed white cube flashes for accepted
    // bass/mid/high events. No tempo, random placement, or volume-driven size.
    static void animateAttackMonitor();
    // Diagnostic: beat flash, beat of the bar, intensity and presence pillars.
    static void animateAudioDataMonitor();
    static void bpm(BpmSpatialMode mode, float sensitivity = 1.0f);

    // General audio diagnostics; reads the same frozen frame as animations.
    // Call regularly to drain its bounded USB queue. Internal static buffers
    // belong only to this method and survive an app's nonlocal exit safely.
    static void debug();
    // Report anyway if the showing card has not called debug for 600 ms.
    static void debugIfQuiet();
    // Reuse the routine's existing snapshot so the report describes the
    // same audio values that produced this frame.
    // A nonzero attack number adds a timestamped record to the serial stream.
    static void debug(const RemoteInputs::AudioFrame &audio, const char *detail = "",
                      uint32_t attackNumber = 0, const uint8_t* displayBins = nullptr);

private:
    struct VolumeCubes;
    struct CylinderResponse;
    struct OctahedronResponse;
    static constexpr float cubeSizeReleaseMs = 45.0f;
    static float trackShapeSize(float previous, float target, float retained);
    static void drawGeqBars(bool inward);
};

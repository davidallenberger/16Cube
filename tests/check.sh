#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
CXX=${CXX:-g++}
# Apple ld and GNU ld use different dead-code elimination switches. The
# acquisition tests deliberately link only the production functions they use.
if [[ "$(uname -s)" == Darwin ]]; then
    discard_unused=(-Wl,-dead_strip)
else
    discard_unused=(-Wl,--gc-sections)
fi
if [[ -d command-board/src && -d render-board/src ]]; then
    command_src="$root/command-board/src"
    command_include="$root/command-board/include"
    render_src="$root/render-board/src"
    render_include="$root/render-board/include"
elif [[ -d command && -d render ]]; then
    # Also support running the tests in the original extracted migration archive.
    command_src="$root/command"
    command_include="$root/command"
    render_src="$root/render"
    render_include="$root/render"
else
    echo 'Place tests/ beside command-board/, render-board/, and shared/.' >&2
    exit 1
fi
[[ -f shared/SharedProtocol.h ]] || { echo 'Missing shared/SharedProtocol.h' >&2; exit 1; }
work="$(mktemp -d "${TMPDIR:-/tmp}/cubina-host-tests.XXXXXX")"
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/command" "$work/render"
# Isolate the board modules from the full project's unrelated SDK headers.
# These are byte-for-byte source copies. Firmware builds remain separate.
stage() {
    local src="$1" inc="$2" dest="$3" file
    shift 3
    for file in "$@"; do
        if [[ -f "$src/$file" ]]; then
            cp "$src/$file" "$dest/$file"
        elif [[ -f "$inc/$file" ]]; then
            cp "$inc/$file" "$dest/$file"
        else
            echo "Missing migrated file: $src/$file (or $inc/$file)" >&2
            exit 1
        fi
    done
}
stage "$command_src" "$command_include" "$work/command" \
    main.cpp BoardConfig.h CommandState.cpp CommandState.h \
    SignalAcquisition.cpp SignalAcquisition.h AudioProcessor.cpp AudioProcessor.h AudioSource.cpp AudioSource.h \
    I2SInput.cpp I2SInput.h Pcm1808.h Inmp441.h AudioTuning.cpp AudioTuning.h KickBand.h LevelMeter.cpp LevelMeter.h \
    AudioDebug.cpp AudioDebug.h Calibration.cpp Calibration.h SoundInput.cpp SoundInput.h SerialCommands.cpp SerialCommands.h \
    MusicPlayer.cpp MusicPlayer.h RenderLink.cpp RenderLink.h DepthCamera.cpp DepthCamera.h AudioAnalysis.h BeatTracker.h HitDetector.h AudioFeatures.h StrongBeatTracker.h PhraseTracker.h VoiceTracker.h UARTSender.cpp UARTSender.h SendTiming.h \
    ModeButton.h DfPlayer.h
stage "$render_src" "$render_include" "$work/render" \
    CubeCore.cpp CubeCore.h CubeSystem.cpp CubeSystem.h \
    TestDemo.h TestDemoAudio.cpp SpacerCheck.h SpacerCheck.cpp UARTReceiver.cpp UARTReceiver.h TouchPad.h GamepadState.h SoundQueue.h GameSound.h ShowMode.h AudioFrame.h AudioFrameClock.h PhraseSteps.h MidrangeBoost.h Audio.cpp AudioCards.cpp AudioCards.h CubeLightLook.h AudioDivisions.cpp AudioMusicBox.cpp AudioCubeLight.cpp AudioForms.cpp AudioPhysics.cpp AudioVoice.cpp Audio.h Depth.cpp Depth.h GeometryEngine.h PinwheelLayout.h Easing.h JuliaRenderer.h BpmRenderer.h
# Stub Drift Rose for the host audio checks. The firmware build compiles
# the actual Streamers effects.
cat > "$work/render/Streamers.h" <<'EOF'
class Streamers {
public:
    static void animateDriftRose3D(uint32_t, CRGBPalette16, uint8_t,
                                   float (*)(), bool (*)(), uint8_t) {}
    static void animateVectorArms(uint32_t, uint8_t, bool (*)()) {}
};
EOF
cat > "$work/render/Flows.h" <<'EOF'
class Flows {
public:
    struct FireSettings {
        bool logTiming = true;
        bool (*keepRunning)() = nullptr;
        float (*fuel)() = nullptr;
        int (*kick)() = nullptr;
        float (*warmth)() = nullptr;
    };
    static void animateFire(uint32_t, const FireSettings&) {}
};
EOF
cat > "$work/render/Swirls.h" <<'EOF'
class Swirls {
public:
    static void animatePinwheelArms(uint32_t, uint8_t, bool, bool (*)()) {}
};
EOF
common=(-DCUBINA_ENABLE_UART_RECEIVER=1 -std=c++11 -I "$root/tests/stubs" -I "$root/shared")
"$CXX" "${common[@]}" -Wall -Wextra -pedantic -fsanitize=address,undefined -g \
    tests/protocol_test.cpp -o "$work/protocol_test"
ASAN_OPTIONS=detect_leaks=0 "$work/protocol_test"
"$CXX" "${common[@]}" -fsyntax-only -I "$work/command" "$work/command/"*.cpp
"$CXX" "${common[@]}" -fsyntax-only -I "$work/render" "$work/render/"*.cpp
echo 'Host syntax checks passed (API stubs, not a firmware/toolchain build).'
"$CXX" "${common[@]}" -pthread -I "$work/command" tests/state_test.cpp -o "$work/state_test"
"$work/state_test"
"$CXX" "${common[@]}" -pthread \
    -I "$work/render" tests/receiver_test.cpp -o "$work/receiver_test"
"$work/receiver_test"

"$CXX" "${common[@]}" -I "$work/render" tests/receiver_startup_test.cpp -o "$work/receiver_startup_test"
"$work/receiver_startup_test"

# Exercise the real physical LED arrays/mapping, rather than setVoxel stubs.
# The enabled diagnostic test reads the real desktop arrays and proves that
# all 265 unmapped positions (and only those) are checked, without repairs or
# serial output inside a frame. Normal host tests leave the scanner disabled.
"$CXX" "${common[@]}" -UCUBINA_ENABLE_UART_RECEIVER -DCUBINA_ENABLE_UART_RECEIVER=0 \
    -DCUBINA_CHECK_SPACERS=1 -DFASTLED_ESP32_I2S_NUM_DMA_BUFFERS=2 \
    -I "$work/render" -fsanitize=address,undefined -g tests/spacer_check_test.cpp \
    -o "$work/spacer_check_test"
ASAN_OPTIONS=detect_leaks=0 "$work/spacer_check_test"

# BurnCube (burncube env): the real Dig-Octa line table against poles 1-16,
# before anything is flashed to the Brainboard.
"$CXX" "${common[@]}" -UCUBINA_ENABLE_UART_RECEIVER -DCUBINA_ENABLE_UART_RECEIVER=0 \
    -DHARDWARE_BURNCUBE -DCUBINA_CHECK_SPACERS=0 \
    -DFASTLED_ESP32_I2S_NUM_DMA_BUFFERS=2 -I "$work/render" \
    -fsanitize=address,undefined -g tests/burncube_mapping_test.cpp \
    -o "$work/burncube_mapping_test"
ASAN_OPTIONS=detect_leaks=0 "$work/burncube_mapping_test"
# The burncube_half env: same wiring, brightness 32.
"$CXX" "${common[@]}" -UCUBINA_ENABLE_UART_RECEIVER -DCUBINA_ENABLE_UART_RECEIVER=0 \
    -DHARDWARE_BURNCUBE -DCUBINA_CHECK_SPACERS=0 \
    -DFASTLED_ESP32_I2S_NUM_DMA_BUFFERS=2 -I "$work/render" \
    -fsanitize=address,undefined -g -DBURNCUBE_VIEW_BRIGHTNESS=32 tests/burncube_mapping_test.cpp \
    -o "$work/burncube_half_test"
ASAN_OPTIONS=detect_leaks=0 "$work/burncube_half_test"

# Phone web remote (burncube_remote env): page brightness can never exceed
# the BRIGHTNESS ceiling; speed stays 25..400 %.
"$CXX" -std=c++17 -Wall -Wextra -fsanitize=address,undefined -g tests/remote_limits_test.cpp \
    -o "$work/remote_limits_test"
ASAN_OPTIONS=detect_leaks=0 "$work/remote_limits_test"

# Touch game pad (page /play): short taps, release when the page goes quiet,
# one player at a time, pausing, and the path into RemoteInputs::gamepad().
"$CXX" "${common[@]}" -UCUBINA_ENABLE_UART_RECEIVER -DCUBINA_ENABLE_UART_RECEIVER=0 \
    -DCUBINA_WEB_REMOTE=1 -I "$work/render" -fsanitize=address,undefined -g \
    tests/touch_pad_test.cpp -o "$work/touch_pad_test"
ASAN_OPTIONS=detect_leaks=0 "$work/touch_pad_test"

# Crossing 2D and Pellet Chase 2D played by bots; Rubik's layer turns.
"$CXX" -std=c++11 -Wall -Wextra -fsanitize=address,undefined -g -O1 tests/face_games_test.cpp \
    -o "$work/face_games_test"
ASAN_OPTIONS=detect_leaks=0 "$work/face_games_test"
"$CXX" -std=c++11 -Wall -Wextra -fsanitize=address,undefined -g -O1 tests/message_test.cpp \
    -o "$work/message_test"
ASAN_OPTIONS=detect_leaks=0 "$work/message_test"

# Which way a player is holding, on the desktop cube and on the BurnCube.
for cube in HARDWARE_DESKTOP HARDWARE_BURNCUBE; do
    "$CXX" "${common[@]}" -D"$cube" -I "$render_src" -fsanitize=address,undefined -g \
        tests/game_input_test.cpp -o "$work/game_input_$cube"
    ASAN_OPTIONS=detect_leaks=0 "$work/game_input_$cube"
done

"$CXX" -std=c++11 -Wall -Wextra -fsanitize=address,undefined -g -O1 tests/piano_test.cpp \
    -o "$work/piano_test"
ASAN_OPTIONS=detect_leaks=0 "$work/piano_test"

# Saving what people send, on a pretend flash, and the owner page's PIN.
"$CXX" -std=c++11 -Wall -Wextra -fsanitize=address,undefined -g -O1 tests/saved_messages_test.cpp \
    -o "$work/saved_messages_test"
ASAN_OPTIONS=detect_leaks=0 "$work/saved_messages_test"
python3 tests/cube_secrets_test.py
python3 tests/game_sounds_test.py

# Exercise the real physical LED arrays/mapping, rather than setVoxel stubs.
# Check both supported canvases using only a temporary header copy; the real
# project's hardware selection stays untouched.
sed '/^#define TARGET_2026_CUBOID/d' "$work/render/CubeCore.h" > "$work/render/CubeCore.full.h"
mv "$work/render/CubeCore.h" "$work/render/CubeCore.saved.h"
mv "$work/render/CubeCore.full.h" "$work/render/CubeCore.h"
for canvas in full cuboid; do
    canvas_flags=()
    if [[ "$canvas" == cuboid ]]; then
        canvas_flags=(-DTARGET_2026_CUBOID)
    fi
    # Bash 3.2 treats an empty array as unset under nounset. Expand only
    # when populated, preserving each flag as its own argument.
    "$CXX" "${common[@]}" ${canvas_flags[@]+"${canvas_flags[@]}"} -I "$work/render" \
        -fsanitize=address,undefined -g tests/bpm_output_test.cpp \
        -o "$work/bpm_output_$canvas"
    ASAN_OPTIONS=detect_leaks=0 "$work/bpm_output_$canvas"

    # Run the SAME production audio routines on both canvas dimensions.
    # Density should scale coverage while preserving bounds and event times.
    "$CXX" "${common[@]}" ${canvas_flags[@]+"${canvas_flags[@]}"} -I "$work/render" \
        -DAUDIO_SERIAL_DEBUG=0 -fsanitize=address,undefined -g \
        tests/audio_playback_test.cpp -o "$work/audio_playback_$canvas"
    ASAN_OPTIONS=detect_leaks=0 "$work/audio_playback_$canvas"
done
mv "$work/render/CubeCore.saved.h" "$work/render/CubeCore.h"

"$CXX" "${common[@]}" -I "$work/command" tests/mode_button_test.cpp -o "$work/mode_button_test"
"$work/mode_button_test"

"$CXX" "${common[@]}" -Wall -Wextra -pedantic -fsanitize=address,undefined -g -I "$work/command" \
    tests/dfplayer_test.cpp -o "$work/dfplayer_test"
ASAN_OPTIONS=detect_leaks=0 "$work/dfplayer_test"

# Return wire: the render board's activity report, damaged and lost bytes.
"$CXX" "${common[@]}" -Wall -Wextra -fsanitize=address,undefined -g \
    tests/render_report_test.cpp -o "$work/render_report_test"
ASAN_OPTIONS=detect_leaks=0 "$work/render_report_test"

"$CXX" "${common[@]}" -I "$work/command" tests/beat_tracker_test.cpp -o "$work/beat_tracker_test"
"$work/beat_tracker_test"

# The numerical reference FFT is only for host verification, never firmware.
# -O1 (2026-11-30): this test plays minutes of simulated audio through the
# whole pipeline; unoptimized under the sanitizers it took ~70 s, most of
# the suite. -O1 keeps both sanitizers fully working.
"$CXX" -I "$root/tests/audio_stubs" "${common[@]}" -I "$work/command" \
    -I "$root/tests/stubs" -ffunction-sections -fdata-sections "${discard_unused[@]}" \
    -fsanitize=address,undefined -g -O1 \
    tests/audio_analysis_test.cpp -o "$work/audio_analysis_test"
ASAN_OPTIONS=detect_leaks=0 "$work/audio_analysis_test"

# Test production packet construction and the scheduler independently of UART.
"$CXX" "${common[@]}" -I "$work/command" -ffunction-sections -fdata-sections \
    "${discard_unused[@]}" tests/sender_timing_test.cpp -o "$work/sender_timing_test"
"$work/sender_timing_test"

"$CXX" "${common[@]}" -I "$work/command" -fsanitize=address,undefined -g \
    tests/sender_rate_limit_test.cpp -o "$work/sender_rate_limit_test"
ASAN_OPTIONS=detect_leaks=0 "$work/sender_rate_limit_test"

# Song intensity and per-group presence: silence, drop vs breakdown, volume
# step, pegging, new-song memory, tonality and pad vs drums (synthetic hops).
"$CXX" "${common[@]}" -Wall -Wextra -pedantic -fsanitize=address,undefined -g -I "$work/command" \
    tests/audio_features_test.cpp -o "$work/audio_features_test"
ASAN_OPTIONS=detect_leaks=0 "$work/audio_features_test"
# Strong (1/3) vs weak (2/4) beats: synthetic accented beats, tempo blip, silence.
"$CXX" "${common[@]}" -Wall -Wextra -pedantic -fsanitize=address,undefined -g -I "$work/command" \
    tests/strong_beat_test.cpp -o "$work/strong_beat_test"
ASAN_OPTIONS=detect_leaks=0 "$work/strong_beat_test"
# Beat in 8-beat phrase: strong beats first, a drop sets beat 1 on a bar line.
"$CXX" "${common[@]}" -Wall -Wextra -pedantic -fsanitize=address,undefined -g -I "$work/command" \
    tests/phrase_tracker_test.cpp -o "$work/phrase_tracker_test"
ASAN_OPTIONS=detect_leaks=0 "$work/phrase_tracker_test"

# Exercise the actual private adapter/public frame contract independently of
# drawing: timing helpers, stale data, event groups, latches and sensitivity.
"$CXX" "${common[@]}" -I "$work/render" -fsanitize=address,undefined -g \
    tests/audio_frame_test.cpp -o "$work/audio_frame_test"
ASAN_OPTIONS=detect_leaks=0 "$work/audio_frame_test"
# Elastic steps: lead-in locks to the phrase, a moved beat 1 costs one step.
"$CXX" "${common[@]}" -Wall -Wextra -pedantic -I "$work/render" -fsanitize=address,undefined -g \
    tests/phrase_steps_test.cpp -o "$work/phrase_steps_test"
ASAN_OPTIONS=detect_leaks=0 "$work/phrase_steps_test"

# Test the actual TestDemo audio player with deterministic drawing routines,
# independently of the physical cube or musical event detector.
"$CXX" "${common[@]}" -I "$work/render" -fsanitize=address,undefined -g \
    tests/audio_deck_test.cpp -o "$work/audio_deck_test"
ASAN_OPTIONS=detect_leaks=0 "$work/audio_deck_test"

# Verify the optional standalone receiver backend independently. Firmware
# retains the tested UART-enabled configuration.
# This separate OFF test defines no Serial/Serial2, millis or FreeRTOS symbols:
# an accidental dependency on those services makes the link fail.
"$CXX" "${common[@]}" -UCUBINA_ENABLE_UART_RECEIVER -DCUBINA_ENABLE_UART_RECEIVER=0 \
    -I "$work/render" -fsanitize=address,undefined -g \
    tests/receiver_disabled_test.cpp -o "$work/receiver_disabled_test"
ASAN_OPTIONS=detect_leaks=0 "$work/receiver_disabled_test"

# The phone pages' list: every enabled animation once, in deck order by group.
python3 tests/card_index_test.py

# The production Julia body and ordered selector run on both canvas sizes.
python3 tests/julia_test.py

# Production fractals, recursive mice, Fibonacci impressions, ribbon/arm
# comparisons, duration control, and clock wrap on both supported canvases.
python3 tests/fractal_test.py
python3 tests/ambient_motion_test.py
python3 tests/kaleidoscope_test.py
python3 tests/tetrahedron_companions_test.py
python3 tests/sine_wave_test.py
python3 tests/soft_point_test.py
python3 tests/clock_motion_test.py
python3 tests/frame_rate_test.py
python3 tests/vertical_streamer_test.py
python3 tests/helix_rope_test.py

# Finished ambient floating rings: geometry and non-audio lifecycle.
python3 tests/floating_rings_test.py

# Full-size geometric shape morphing and shared core rasterization.
python3 tests/shape_morph_test.py

# Coordinated particle reformation with material-attached color.
python3 tests/particle_reform_test.py

# Damped spring mass and shared anti-aliased coil geometry.
python3 tests/spring_sculpture_test.py

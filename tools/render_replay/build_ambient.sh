#!/usr/bin/env bash
# Build ambient_power: the real TestDemo ambient deck on the host (see
# ambient_power.cpp). Needs tools/render_replay/build.sh to have run once.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
fl="$root/render-board/.pio/libdeps/esp32dev/FastLED/src"
b="$root/tools/render_replay/build"
[[ -f "$b/libfastled_host.a" ]] || "$root/tools/render_replay/build.sh"
CXX=${CXX:-clang++}
# BURNCUBE=1: the BurnCube build settings (deck speed scaling), receiver off.
if [[ "${BURNCUBE:-0}" == 1 ]]; then
    defs=(-DFASTLED_STUB_IMPL -DFASTLED_TESTING -DHARDWARE_BURNCUBE -DCUBINA_ENABLE_UART_RECEIVER=0 -DINCLUDE_CURATED_PALETTES=1 -DCUBINA_CHECK_SPACERS=0)
else
    defs=(-DFASTLED_STUB_IMPL -DFASTLED_TESTING -DCUBINA_ENABLE_UART_RECEIVER=1 -DINCLUDE_CURATED_PALETTES=1 -DCUBINA_CHECK_SPACERS=0)
fi
inc=(-I "$root/tools/render_replay/shim" -I "$fl" -I "$root/render-board/src" -I "$root/shared" -I "$root/tests/stubs"
     -include "$root/tools/render_replay/ambient_extras.h")
objs=()
for f in Icons IconArt Letters Games/Rubiks Games/Tetris AudioShapes AudioCards AudioDivisions AudioMusicBox AudioCubeLight AudioForms AudioPhysics AudioVoice ParticleEffects CuratedPalettes AppMemory; do
    o="$b/amb_$(basename "$f").o"
    "$CXX" -std=gnu++17 -O2 -w "${defs[@]}" "${inc[@]}" -c "$root/render-board/src/$f.cpp" -o "$o"
    objs+=("$o")
done
"$CXX" -std=gnu++17 -O2 -w "${defs[@]}" "${inc[@]}" "$root/tools/render_replay/ambient_power.cpp" \
    "${objs[@]}" "$b/libfastled_host.a" -o "$root/tools/render_replay/ambient_power"
echo "Built tools/render_replay/ambient_power"

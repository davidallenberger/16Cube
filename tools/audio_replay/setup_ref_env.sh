#!/bin/bash
# Rebuild the Mac-only reference environment (beat_this, librosa, Demucs)
# from requirements-ref.txt, then fetch and check the beat_this checkpoint.
#
#   bash tools/audio_replay/setup_ref_env.sh            # beat_this only
#   bash tools/audio_replay/setup_ref_env.sh --demucs   # also Demucs' htdemucs model
#
# Only needed to make references for NEW songs (or vocal stems): the
# suite's 28 references are committed in references/, so scoring needs
# just the songs. Environment: ~/.venvs/cube-ref (REF_VENV overrides),
# which is rhythm_suite.py's default REF_PYTHON. Downloads about 1 GB.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
VENV="${REF_VENV:-$HOME/.venvs/cube-ref}"
PYTHON="${PYTHON:-python3.14}"
CKPT="$HOME/.cache/torch/hub/checkpoints/beat_this-final0.ckpt"
CKPT_SHA256="8c328b45f59d8dd3dff219253ff6a8d6482be57d0133a29140e2febbf8eb8331"

if ! command -v "$PYTHON" >/dev/null; then
    echo "Needs $PYTHON (the pins were made on Python 3.14.4 from python.org)." >&2
    echo "Install it, or set PYTHON=/path/to/python3.14." >&2
    exit 1
fi
"$PYTHON" -m venv "$VENV"
"$VENV/bin/pip" install --quiet --upgrade pip
"$VENV/bin/pip" install -r "$HERE/requirements-ref.txt"

# beat_this downloads its checkpoint (81 MB, CPJKU's server) on first use.
"$VENV/bin/python" -c 'from beat_this.inference import File2Beats; File2Beats(checkpoint_path="final0", device="cpu", dbn=False)'
actual="$(shasum -a 256 "$CKPT" | cut -d' ' -f1)"
if [ "$actual" != "$CKPT_SHA256" ]; then
    echo "beat_this checkpoint differs from the one the references were made with:" >&2
    echo "  $CKPT" >&2
    echo "  expected $CKPT_SHA256" >&2
    echo "  got      $actual" >&2
    exit 1
fi
echo "beat_this checkpoint OK"

if [ "${1:-}" = "--demucs" ]; then
    "$VENV/bin/python" -c 'from demucs.pretrained import get_model; get_model("htdemucs")'
    echo "Demucs htdemucs OK"
fi
echo "Reference environment ready: $VENV/bin/python"

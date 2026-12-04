#!/usr/bin/env python3
"""Real-music tempo and beat regression suite (Mac only, slow).

Replays every song in rhythm_songs.txt through the unmodified command-board
analysis (audio_replay, hardware model), scores it against beat_this
reference beats (reference.py --beat-this) and compares it with the
committed baseline (rhythm_baseline.json).

Changes are judged by a consensus vote (owner, 2026-12-01), not a strict
ratchet. The vote uses beat F, the share of our beats landing within 70 ms
of the reference beats (precision and recall combined); BPM right, lock time
and on-beat share are reported but do not vote. A change passes when all of:
  1. Majority: at least two thirds of the tuning songs improve or hold
     (F no more than 0.01 below baseline).
  2. Net gain: mean F over the tuning songs rises by at least 0.01.
  3. Guardrail: no song (tuning or held out) loses more than 0.05 F.
  4. Held out: songs marked "holdout" are never used while tuning; their
     mean F must not fall. They catch settings fitted to the tuning songs.
--update records the new numbers only when the vote passes (or when the
only differences are newly added songs); --force overrides.

    python3 tools/audio_replay/rhythm_suite.py                      # score and vote
    python3 tools/audio_replay/rhythm_suite.py --replay "--tempo-prior 125"
    python3 tools/audio_replay/rhythm_suite.py --update             # record a passing change

Songs are the owner's own files, kept in reference_songs/ (git-ignored):
one path per line in rhythm_songs.txt, relative to this folder or absolute,
'#' comments allowed; prefix a line with "holdout " to hold the song out.
To add a song, drop it in reference_songs/, list it and run --update (its
reference is made on first use; a new song has no baseline and does not
vote until then), then commit its references/*.ref.json and
reference_songs.sha256. Converted audio and replays are cached in
captures/rhythm/ (git-ignored, rebuilt on demand). References are committed
in references/; making one needs the environment from setup_ref_env.sh
(~/.venvs/cube-ref; REF_PYTHON overrides). Before scoring, every song is
checked against reference_songs.sha256: a missing song or a different file
stops the run (--allow-changed scores anyway). --only NAME runs a subset
while iterating (no --update then).
"""
import hashlib
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
CACHE = os.path.join(HERE, "captures", "rhythm")   # WAVs and replay CSVs (git-ignored, rebuilt).
# Committed (2026-12-04), so a new Mac can score the suite with only the
# songs: references made once by beat_this, and the songs' SHA-256 so a
# restored or re-downloaded file that differs is caught, not scored.
REFS = os.path.join(HERE, "references")
MANIFEST = os.path.join(HERE, "reference_songs.sha256")
SONGS = os.path.join(HERE, "rhythm_songs.txt")
BASELINE = os.path.join(HERE, "rhythm_baseline.json")
REPLAY = os.path.join(HERE, "audio_replay")
REF_PYTHON = os.environ.get("REF_PYTHON", os.path.expanduser("~/.venvs/cube-ref/bin/python"))
# The hardware model (README: bt/mac-pcm1808 chain, measured module filter).
MODEL = ["--no-normalize", "--chain-db", "-34", "--pcm-lowpass", "203", "--correct", "203.2", "--gate", "0.000061",
         # Each song starts after 8 s of silence, as live playback does
         # (2026-12-04). Starting on the file's first sample flattered the
         # bar (the count began on the song's beat 1 by luck) and beat F
         # (0.80 -> 0.77): Lay Low's intro locks at 163 BPM after silence.
         "--lead-silence", "8"]
METRICS = ["beat_f", "bpm_right", "on_beat", "locked", "bars4", "pair_right", "bar_right", "slips"]
# Bar columns (2026-12-03, shown, never voting): bars4 = share of reference
# beats in 4-beat bars (below ~80% the reference's bar starts are unreliable),
# pair_right = our strong beat on 1+3 (in 4-beat bars), bar_right = our
# beat in phrase (mod 4) on the reference's place in the bar (2026-12-04,
# chance 25%), slips = extra or missing beats in our count per minute (each
# moves an 8-beat cycle).
FORMAT = {"beat_f": ("{:.2f}", "{:+.2f}"), "slips": ("{:.1f}/m", "{:+.1f}")}
# Consensus vote on beat F (see the module docstring).
HOLD = 0.01        # A song "holds" if its F is no more than this below baseline.
MAJORITY = 2 / 3   # Share of tuning songs that must improve or hold.
NET_GAIN = 0.01    # Mean F gain needed over the tuning songs.
GUARDRAIL = 0.05   # No song may lose more F than this.
# Extra replay flags for experiments: --replay "--tempo-prior 125 ..." (no --update then).
EXTRA = sys.argv[sys.argv.index("--replay") + 1].split() if "--replay" in sys.argv else []


def slug(path):
    base = os.path.splitext(os.path.basename(path))[0]
    return re.sub(r"[^a-z0-9]+", "_", base.lower()).strip("_")[:40]


def songs():
    """[(path, held_out)] from rhythm_songs.txt."""
    out = []
    for line in open(SONGS):
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        held = line.startswith("holdout ")
        path = os.path.expanduser(line[len("holdout "):].strip() if held else line)
        out.append((path if os.path.isabs(path) else os.path.join(HERE, path), held))
    return out


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def manifest():
    """{path relative to this folder: sha256} from reference_songs.sha256."""
    out = {}
    if os.path.exists(MANIFEST):
        for line in open(MANIFEST):
            if line.strip() and not line.startswith("#"):
                digest, rel = line.rstrip("\n").split("  ", 1)
                out[rel] = digest
    return out


def check_songs(paths):
    """Stop before scoring if a song is missing or not the file the baseline
    was recorded with. Returns {rel: sha256} for the songs found."""
    known, found, missing, changed = manifest(), {}, [], []
    for path in paths:
        rel = os.path.relpath(path, HERE)
        if not os.path.exists(path):
            missing.append(rel)
            continue
        found[rel] = sha256(path)
        if rel in known and known[rel] != found[rel]:
            changed.append(rel)
    if missing:
        print("Missing songs (restore reference_songs/ from your backup; see README, Rebuilding):")
        for rel in missing:
            print("  " + rel)
    if changed:
        print("Songs that differ from the ones the baseline was recorded with (another encode?):")
        for rel in changed:
            print("  " + rel)
        print("Restore the original files, or re-record: delete their references/*.ref.json and run --update --force.")
    if missing or (changed and "--allow-changed" not in sys.argv):
        sys.exit(1)
    return found


def write_manifest(found):
    lines = ["# SHA-256 of each suite song (shasum -a 256 -c reference_songs.sha256),",
             "# written by rhythm_suite.py --update. The songs are the owner's own files,",
             "# not in git: back up reference_songs/."]
    lines += [f"{found[rel]}  {rel}" for rel in sorted(found)]
    open(MANIFEST, "w").write("\n".join(lines) + "\n")


def vote(results, base, held):
    """Consensus verdict on beat F: (passed, changed, reasons)."""
    tuning = [n for n in results if n in base and n not in held]
    holdout = [n for n in results if n in base and n in held]
    delta = {n: results[n]["beat_f"] - base[n]["beat_f"] for n in tuning + holdout}
    changed = any(abs(d) > 0.005 for d in delta.values())
    reasons = []
    if tuning:
        holding = sum(delta[n] >= -HOLD for n in tuning)
        mean = sum(delta[n] for n in tuning) / len(tuning)
        if holding < MAJORITY * len(tuning):
            reasons.append(f"majority: {holding}/{len(tuning)} tuning songs improve or hold (need {MAJORITY:.0%})")
        if mean < NET_GAIN:
            reasons.append(f"net gain: mean F {mean:+.3f} (need +{NET_GAIN:.2f})")
    broken = [f"{n} {delta[n]:+.2f}" for n in delta if delta[n] < -GUARDRAIL]
    if broken:
        reasons.append("guardrail: " + ", ".join(broken))
    if holdout:
        mean = sum(delta[n] for n in holdout) / len(holdout)
        if mean < -0.005:
            reasons.append(f"held out: mean F {mean:+.3f}")
    return not reasons, changed, reasons


def run(cmd):
    return subprocess.run(cmd, check=True, capture_output=True, text=True).stdout


def score(path):
    name = slug(path)
    wav = os.path.join(CACHE, name + ".wav")
    ref = os.path.join(REFS, name + ".ref.json")
    csv = os.path.join(CACHE, name + ".csv")
    if not os.path.exists(wav):
        run(["afconvert", "-f", "WAVE", "-d", "LEF32@31250", "--src-complexity", "bats", "-r", "127", path, wav])
    if not os.path.exists(ref):
        run([REF_PYTHON, os.path.join(HERE, "reference.py"), wav, ref, "--beat-this"])
    run([REPLAY, wav] + MODEL + EXTRA + ["--csv", csv])
    text = run([sys.executable, os.path.join(HERE, "score_rhythm.py"), csv, ref])
    pct = lambda pattern: float(re.search(pattern, text).group(1))
    opt = lambda pattern: float(re.search(pattern, text).group(1)) if re.search(pattern, text) else 0.0
    return name, {
        "bars4": opt(r"beats in 4-beat bars (\d+)%"),
        "pair_right": opt(r"strong beats .* right (\d+)%"),
        "bar_right": opt(r"bar position .* right (\d+)%"),
        "slips": opt(r"slips \(([0-9.]+)/min\)"),
        "ref_bpm": round(json.load(open(ref))["tempo"], 1),
        "locked": pct(r"locked (\d+)%"),
        "bpm_right": pct(r"while active: BPM right (\d+)%"),
        "beat_f": pct(r"predicted beats \(all active\): F ([0-9.]+)"),
        "on_beat": pct(r"on the reference grid: on (\d+)%"),
    }


def main():
    os.makedirs(CACHE, exist_ok=True)
    os.makedirs(REFS, exist_ok=True)
    only = sys.argv[sys.argv.index("--only") + 1] if "--only" in sys.argv else None
    found = check_songs([p for p, _ in songs() if not only or only in slug(p)])
    base = json.load(open(BASELINE)) if os.path.exists(BASELINE) else {}
    results, held = {}, set()
    print(f"{'song':42} {'ref':>6} " + " ".join(f"{m:>16}" for m in METRICS))
    for path, held_out in songs():
        if only and only not in slug(path):
            continue
        name, m = score(path)
        results[name] = m
        if held_out:
            held.add(name)
        cells = []
        for k in METRICS:
            old = base.get(name, {}).get(k)
            shown, change = FORMAT.get(k, ("{:.0f}%", "{:+.0f}"))
            delta = "" if old is None else change.format(m[k] - old)
            value = shown.format(m[k])
            cells.append(f"{value + (' (' + delta + ')' if delta else ''):>16}")
        tag = " [held out]" if held_out else (" [new]" if name not in base else "")
        print(f"{(name + tag)[:42]:42} {m['ref_bpm']:>6} " + " ".join(cells), flush=True)
    if results:
        mean = {k: sum(r[k] for r in results.values()) / len(results) for k in METRICS}
        print(f"{'MEAN':42} {'':>6} " + " ".join(f"{mean[k]:>16.2f}" for k in METRICS))
    passed, changed, reasons = vote(results, base, held)
    new = [n for n in results if n not in base]
    if not changed:
        print("VOTE: no change in beat F" + (f"; new songs: {', '.join(new)}" if new else ""))
    else:
        print("VOTE: PASS" if passed else "VOTE: FAIL - " + "; ".join(reasons))
    if "--update" in sys.argv:
        if only or EXTRA:
            sys.exit("--update needs the whole suite with firmware defaults (no --only/--replay)")
        if changed and not passed and "--force" not in sys.argv:
            sys.exit("not updating: the change failed the vote (use --force to accept)")
        json.dump(results, open(BASELINE, "w"), indent=1, sort_keys=True)
        write_manifest(found)
        print(f"baseline updated: {BASELINE}")
    sys.exit(0 if passed or not changed else 1)


if __name__ == "__main__":
    main()

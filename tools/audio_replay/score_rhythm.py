#!/usr/bin/env python3
"""Score the command board's tempo, beat phase, kicks and attacks against a
reference (reference.py output). Pure standard library.

    python3 score_rhythm.py replay.csv reference.json [--tolerance 0.07]

replay.csv comes from audio_replay --csv. Times are matched within the
tolerance (70 ms, the usual beat-tracking window). The median signed offset
is reported so a constant pipeline latency is visible rather than hidden.
"""
import bisect
import csv
import json
import statistics
import sys


def match(events, reference, tolerance):
    """Greedy one-to-one matching; returns (hits, offsets)."""
    used = set()
    offsets = []
    for t in events:
        i = bisect.bisect_left(reference, t - tolerance)
        best = None
        while i < len(reference) and reference[i] <= t + tolerance:
            if i not in used and (best is None or abs(reference[i] - t) < abs(reference[best] - t)):
                best = i
            i += 1
        if best is not None:
            used.add(best)
            offsets.append(t - reference[best])
    return len(offsets), offsets


def match_index(events, reference, tolerance):
    """Greedy one-to-one matching; returns [(event index, reference index)]."""
    used = set()
    pairs = []
    for k, t in enumerate(events):
        i = bisect.bisect_left(reference, t - tolerance)
        best = None
        while i < len(reference) and reference[i] <= t + tolerance:
            if i not in used and (best is None or abs(reference[i] - t) < abs(reference[best] - t)):
                best = i
            i += 1
        if best is not None:
            used.add(best)
            pairs.append((k, best))
    return pairs


def bar_positions(beats, downbeats, tolerance):
    """For each reference beat index: (position in its bar from 0, bar length
    in beats), or None before the first downbeat or after the last."""
    starts = sorted({i for _, i in match_index(downbeats, beats, tolerance)})
    out = {}
    for a, b in zip(starts, starts[1:]):
        for i in range(a, b):
            out[i] = (i - a, b - a)
    return out


def bar_report(events, pair_values, numbers, beats, downbeats, tolerance, minutes, phrase_values=None):
    """Bar-level scoring (2026-12-03). Prints the reference's bar lengths (its
    downbeats are unreliable on some songs: 2-beat or 1-beat "bars"), whether
    our strong/weak beat matches beats 1+3 vs 2+4, and how often our beat
    count slips against the reference (every slip moves an 8-beat cycle off
    the bar)."""
    pos = bar_positions(beats, downbeats, tolerance)
    lengths = {}
    for _, n in pos.values():
        lengths[n] = lengths.get(n, 0) + 1
    total = max(1, len(pos))
    four = lengths.get(4, 0) / total
    print("reference bars: beats in 4-beat bars {:.0%}, 3: {:.0%}, 2: {:.0%}, 1: {:.0%}, other {:.0%}".format(
        four, lengths.get(3, 0) / total, lengths.get(2, 0) / total, lengths.get(1, 0) / total,
        1 - sum(lengths.get(k, 0) for k in (1, 2, 3, 4)) / total))
    pairs = match_index(events, beats, tolerance)
    in_four = [(k, i) for k, i in pairs if i in pos and pos[i][1] == 4]
    known = [(k, i) for k, i in in_four if pair_values[k] in (0, 1)]
    right = sum((pair_values[k] == 0) == (pos[i][0] % 2 == 0) for k, i in known)
    print("strong beats (1+3 vs 2+4) in 4-beat bars: known on {:.0%} of our matched beats, right {:.0%}".format(
        len(known) / max(1, len(in_four)), right / max(1, len(known))))
    if phrase_values is not None:
        # Beat in phrase (v7, 2026-12-04): its position mod 4 against the
        # reference's place in the bar. Chance is 25%.
        placed = [(k, i) for k, i in in_four if phrase_values[k] < 8]
        on = sum(phrase_values[k] % 4 == pos[i][0] for k, i in placed)
        print("bar position (beat in phrase mod 4) in 4-beat bars: known on {:.0%} of our matched beats, right {:.0%}".format(
            len(placed) / max(1, len(in_four)), on / max(1, len(placed))))
    # Beat count against the reference: a slip is a change of (our beat number
    # - reference beat number) between consecutive matched beats. Our beats
    # are numbered by every phase wrap, active or not, as the cube counts.
    # Our beats per reference beat: 1, or 2 at double time, 0.5 at half. A
    # change of (our beat number - ratio x reference number) is a slip (an
    # extra or missing beat in our count) unless the next 8 matched beats
    # settle at another ratio: then it is a level change (ours or the
    # reference's, e.g. a reference that marks an intro at half tempo).
    snap = lambda x: min((0.5, 1.0, 2.0), key=lambda r: abs(r - x))
    steps = [(numbers[b[0]] - numbers[a[0]]) / (b[1] - a[1]) if b[1] > a[1] else 1.0
             for a, b in zip(pairs, pairs[1:])]
    ratio = snap(statistics.median(steps[:8])) if steps else 1.0
    slips, levels, run, longest = 0, 0, 0, 0
    previous = None
    for j, (k, i) in enumerate(pairs):
        d = numbers[k] - ratio * i
        if previous is not None and d != previous:
            ahead = steps[j - 1:j + 7]
            local = snap(statistics.median(ahead)) if ahead else ratio
            if local != ratio:
                ratio = local
                levels += 1
                d = numbers[k] - ratio * i
            else:
                slips += 1
                run = 0
        run += 1
        longest = max(longest, run)
        previous = d
    print("beat count vs reference: {} slips ({:.1f}/min), {} level changes, longest steady run {} matched beats".format(
        slips, slips / minutes, levels, longest))


def prf(events, reference, tolerance):
    hits, offsets = match(events, reference, tolerance)
    p = hits / len(events) if events else 0.0
    r = hits / len(reference) if reference else 0.0
    f = 2 * p * r / (p + r) if p + r else 0.0
    off = statistics.median(offsets) * 1000 if offsets else float("nan")
    return p, r, f, off


def grid_phase(events, beats):
    """Each event's position on the reference beat grid, -0.5..0.5 beat."""
    out = []
    for t in events:
        i = bisect.bisect_right(beats, t) - 1
        if 0 <= i < len(beats) - 1:
            x = (t - beats[i]) / (beats[i + 1] - beats[i])
            out.append(x - 1 if x >= 0.5 else x)
    return out


def main():
    replay, ref_path = sys.argv[1], sys.argv[2]
    tolerance = float(sys.argv[sys.argv.index("--tolerance") + 1]) if "--tolerance" in sys.argv else 0.07
    ref = json.load(open(ref_path))
    # Rows before the song (replay --lead-silence) have negative times: not scored.
    rows = [r for r in csv.DictReader(open(replay)) if float(r["t"]) >= 0.0]
    duration = float(rows[-1]["t"])
    ref_beats = [t for t in ref["beats"] if t <= duration]
    ref_onsets = [t for t in ref["onsets"] if t <= duration]
    strong = [t for t, s in zip(ref["onsets"], ref["onset_strength"]) if s >= 0.5 and t <= duration]
    music = [t for t in ref_beats]
    start, end = (music[0], music[-1]) if music else (0.0, duration)

    kicks, attacks, predicted, predicted_active, pair_active, number_active = [], [], [], [], [], []
    phrase_active = []
    wraps = 0
    bpm_active = bpm_active_good = 0
    locked_rows = active_rows = music_rows = 0
    bpm_good = bpm_octave = bpm_locked = 0
    prev = None
    for row in rows:
        t = float(row["t"])
        flags = int(row["flags"])
        phase = int(row["phase"])
        bpm = float(row["bpm"])
        in_music = start <= t <= end
        music_rows += in_music
        active_rows += in_music and bool(flags & 1)
        locked = bool(flags & 2)
        if in_music and flags & 1 and bpm > 0:
            bpm_active += 1
            bpm_active_good += abs(bpm / ref["tempo"] - 1) < 0.04
        if in_music and locked:
            locked_rows += 1
            if bpm > 0:
                bpm_locked += 1
                ratio = bpm / ref["tempo"]
                if abs(ratio - 1) < 0.04:
                    bpm_good += 1
                elif min(abs(ratio - 2), abs(ratio - 0.5)) < 0.08:
                    bpm_octave += 1
        if prev is not None:
            if int(row["beatCount"]) > int(prev["beatCount"]):
                kicks.append(t)
            if int(row["attackCount"]) > int(prev["attackCount"]):
                attacks.append(t)
            # A predicted beat is where the phase wraps (65535 -> 0).
            wrapped = phase < int(prev["phase"]) - 32768
            if locked and wrapped:
                predicted.append(t)
            if wrapped:
                wraps += 1  # Every wrap, like the cube's own beat counter.
            if flags & 1 and bpm > 0 and wrapped and in_music:
                predicted_active.append(t)
                pair_active.append(int(row.get("beatInPair", 255) or 255))
                phrase_active.append(int(row.get("beatInPhrase", 255) or 255))
                number_active.append(wraps)
        prev = row

    minutes = (end - start) / 60 or 1
    print(f"reference: {ref['tempo']} BPM, {len(ref_beats)} beats ({ref.get('beat_source', 'librosa')}), "
          f"{len(ref_onsets)} onsets ({len(strong)} strong)")
    downbeats = [t for t in ref.get("downbeats", []) if t <= duration]
    print(f"tempo: active {active_rows / music_rows:.0%}, locked {locked_rows / music_rows:.0%}; "
          f"while locked BPM right {bpm_good / max(1, bpm_locked):.0%}, half/double {bpm_octave / max(1, bpm_locked):.0%}")
    print(f"while active: BPM right {bpm_active_good / max(1, bpm_active):.0%}")
    p, r, f, off = prf(predicted_active, ref_beats, tolerance)
    print(f"predicted beats (all active): F {f:.2f} (precision {p:.0%}, recall {r:.0%}), median offset {off:+.0f} ms")
    ph = grid_phase(predicted_active, ref_beats)
    if ph:
        on = sum(abs(x) < 0.15 for x in ph) / len(ph)
        half = sum(abs(x) > 0.35 for x in ph) / len(ph)
        print(f"predicted beats on the reference grid: on {on:.0%}, half a beat off {half:.0%}, between {1 - on - half:.0%}")
        sections = {}
        for t, x in zip(predicted_active, ph):
            sections.setdefault(int(t // 15), []).append(abs(x) > 0.35)
        print("half-beat-off share per 15 s: " + " ".join(
            f"{sum(v) / len(v):.1f}" if v else "-" for v in (sections.get(k, []) for k in range(int(duration // 15) + 1))))
    if downbeats:
        bar_report(predicted_active, pair_active, number_active, ref_beats, downbeats, tolerance, minutes,
                   phrase_active if "beatInPhrase" in rows[0] else None)
    p, r, f, off = prf(predicted, ref_beats, tolerance)
    print(f"predicted beats (locked only): F {f:.2f} (precision {p:.0%}, recall {r:.0%}), median offset {off:+.0f} ms")
    p, r, f, off = prf(kicks, ref_beats, tolerance)
    print(f"kicks vs beats: {len(kicks) / minutes:.0f}/min, F {f:.2f} (precision {p:.0%}, recall {r:.0%}), offset {off:+.0f} ms")
    p, r, f, off = prf(attacks, ref_onsets, tolerance)
    print(f"attacks vs onsets: {len(attacks) / minutes:.0f}/min, F {f:.2f} (precision {p:.0%}, recall {r:.0%}), offset {off:+.0f} ms")
    p, r, f, off = prf(attacks, strong, tolerance)
    print(f"attacks vs strong onsets: precision {p:.0%}, recall {r:.0%}")
    dense = [t for t in ref.get("onsets_dense", []) if t <= duration]
    if dense:
        p, r, f, off = prf(attacks, dense, tolerance)
        print(f"attacks vs any onset (dense, {len(dense) / minutes:.0f}/min): precision {p:.0%}")
    p, r, f, off = prf(attacks, ref_beats, tolerance)
    print(f"attacks on a beat: {p:.0%}")
    # Per group (bits match the renderer: low 0x000F, mid 0x07F0, high 0xF800).
    names = ("low", "mid", "high")
    masks = (0x000F, 0x07F0, 0xF800)
    per = {n: [] for n in names}
    prev = None
    for row in rows:
        if prev is not None and int(row["attackCount"]) > int(prev["attackCount"]):
            for n, m in zip(names, masks):
                if int(row["attackBands"]) & m:
                    per[n].append(float(row["t"]))
        prev = row
    parts = []
    for n in names:
        p, r, f, off = prf(per[n], ref_onsets, tolerance)
        parts.append(f"{n} {len(per[n]) / minutes:.0f}/min ({p:.0%} on onsets)")
    print("attack groups: " + ", ".join(parts))
    # Rate by 15 s section: hits should follow the music (busier drops).
    sections = {}
    for t in attacks:
        sections[int(t // 15)] = sections.get(int(t // 15), 0) + 1
    print("attacks per 15 s: " + " ".join(str(sections.get(k, 0)) for k in range(int(duration // 15) + 1)))


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Survey candidate songs for the rhythm suite (2026-12-04).

    python3 tools/audio_replay/survey.py [MUSIC_DIR] [FILTER]     # default ~/Desktop/music
    JOBS=4 python3 tools/audio_replay/survey.py ~/Music/new

For every audio file in MUSIC_DIR not already in the suite: convert it as
the suite does, make a beat_this reference (setup_ref_env.sh), replay it
with the suite's hardware model (after 8 s of silence) and score it, plus
descriptors that say whether the reference can be trusted and what the
song would add: dynamics, quiet share, tempo steadiness (ibi_cv, the 5-95%
range of 8-beat local tempo), longest beat gap, beat coverage, beats per
bar. Results: captures/survey/out/<song>.json and captures/survey/survey.json.

How songs were chosen on 2026-12-04 (README, "28 songs"): keep songs whose
reference is steady (no octave flips in 20 s windows, coverage >= ~0.75,
mostly 4-beat bars) and that add a failure the suite lacks; skip 3/4 and 6/8
songs, rubato ballads, duplicate edits and songs already tracked well.
Converted WAVs are deleted after each song (40 songs took 2.7 GB).
"""
import json, os, re, subprocess, sys, struct
from concurrent.futures import ThreadPoolExecutor
import numpy as np
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import rhythm_suite as rs
OUT = os.path.join(H, 'captures', 'survey')
MUSIC = os.path.expanduser(sys.argv[1] if len(sys.argv) > 1 else '~/Desktop/music')
FILTER = sys.argv[2].lower() if len(sys.argv) > 2 else ''
AUDIO = ('.m4a', '.mp3', '.wav', '.aif', '.aiff', '.flac')
suite = {rs.slug(p) for p, _ in rs.songs()}
songs = sorted(f for f in os.listdir(MUSIC) if f.lower().endswith(AUDIO) and rs.slug(f) not in suite and FILTER in f.lower())


def run(cmd):
    return subprocess.run(cmd, check=True, capture_output=True, text=True).stdout


def read_wav(path):
    b = open(path, 'rb').read(); i = 12
    while i < len(b):
        cid, size = b[i:i+4], struct.unpack('<I', b[i+4:i+8])[0]
        if cid == b'data': return np.frombuffer(b[i+8:i+8+size], dtype='<f4').reshape(-1, 2)
        i += 8 + size + (size & 1)


def descriptors(wav, ref):
    beats = np.array(ref['beats']); downs = np.array(ref.get('downbeats', []))
    x = read_wav(wav).mean(axis=1); fs = 31250; dur = len(x) / fs
    win = fs; n = len(x) // win
    rms = np.sqrt(np.mean(x[:n*win].reshape(n, win) ** 2, axis=1) + 1e-12); db = 20 * np.log10(rms)
    loud = db[db > db.max() - 40]
    d = {'duration': round(dur, 1)}
    d['dyn_p90_p10_db'] = round(float(np.percentile(loud, 90) - np.percentile(loud, 10)), 1)
    d['quiet_share'] = round(float(np.mean(db < np.percentile(db, 90) - 15)), 2)  # Seconds 15 dB under the loud level.
    if len(beats) > 8:
        ibi = np.diff(beats); med = np.median(ibi)
        d['tempo'] = round(60 / med, 1)
        ok = ibi < 1.6 * med
        d['ibi_cv'] = round(float(np.std(ibi[ok]) / np.mean(ibi[ok])), 3)
        loc = np.array([60 / np.median(ibi[i:i+8]) for i in range(0, len(ibi) - 8, 4)])  # Local tempo, 8-beat windows.
        d['tempo_range'] = [round(float(np.percentile(loc, 5)), 1), round(float(np.percentile(loc, 95)), 1)]
        d['tempo_by_20s'] = [round(float(np.median(60 / ibi[(beats[:-1] >= t) & (beats[:-1] < t + 20)])), 0)
                             if np.sum((beats[:-1] >= t) & (beats[:-1] < t + 20)) > 4 else None
                             for t in range(0, int(dur), 20)]  # Octave flips show here.
        d['first_beat'] = round(float(beats[0]), 1)
        d['longest_gap_s'] = round(float(ibi.max()), 1)
        d['beat_coverage'] = round(float(np.sum(ibi[ok]) / dur), 2)
        if len(downs) > 4:
            per_bar = np.array([np.sum((beats >= a - 1e-3) & (beats < b - 1e-3)) for a, b in zip(downs[:-1], downs[1:])])
            vals, cnt = np.unique(per_bar, return_counts=True)
            d['beats_per_bar'] = {int(v): round(float(c / len(per_bar)), 2) for v, c in zip(vals, cnt) if c / len(per_bar) >= 0.05}
    return d


def go(f):
    sl = rs.slug(f); wav = f'{OUT}/{sl}.wav'; refp = f'{OUT}/out/{sl}.ref.json'; csv = f'{OUT}/out/{sl}.csv'; res = f'{OUT}/out/{sl}.json'
    if os.path.exists(res): return json.load(open(res))
    try:
        run(['afconvert', '-f', 'WAVE', '-d', 'LEF32@31250', '--src-complexity', 'bats', '-r', '127', os.path.join(MUSIC, f), wav])
        if not os.path.exists(refp):
            run([rs.REF_PYTHON, f'{H}/reference.py', wav, refp, '--beat-this'])
        run([rs.REPLAY, wav] + rs.MODEL + ['--csv', csv])
        t = run([sys.executable, f'{H}/score_rhythm.py', csv, refp])
        g = lambda p: float(re.search(p, t).group(1)) if re.search(p, t) else float('nan')
        m = dict(file=f, slug=sl, beat_f=g(r"predicted beats \(all active\): F ([0-9.]+)"), bpm_right=g(r"while active: BPM right (\d+)%"),
                 on_beat=g(r"on the reference grid: on (\d+)%"), locked=g(r"locked (\d+)%"), bars4=g(r"beats in 4-beat bars (\d+)%"),
                 pair_right=g(r"strong beats .* right (\d+)%"), bar_right=g(r"bar position .* right (\d+)%"), slips=g(r"slips \(([0-9.]+)/min\)"))
        a = np.genfromtxt(csv, delimiter=',', names=True, usecols=('t', 'bpm', 'flags', 'voice', 'volumeRaw'))
        a = a[a['t'] >= 0]
        lk = (a['flags'].astype(int) & 2) != 0
        m['our_bpm_median'] = round(float(np.median(a['bpm'][lk])), 1) if lk.any() else 0
        m['voice_mean'] = round(float(np.mean(a['voice'])) / 255, 2)
        ref = json.load(open(refp)); m.update(descriptors(wav, ref)); m['ref_tempo'] = round(ref['tempo'], 1)
        json.dump(m, open(res, 'w'))
        print('done', f, flush=True)
        return m
    except Exception as e:
        print('FAIL', f, e, flush=True)
        return dict(file=f, error=str(e))
    finally:
        for p in (wav, csv):
            if os.path.exists(p): os.remove(p)


if __name__ == '__main__':
    os.makedirs(f'{OUT}/out', exist_ok=True)
    print(f'{len(songs)} songs in {MUSIC} not in the suite', flush=True)
    with ThreadPoolExecutor(int(os.environ.get('JOBS', '3'))) as ex:
        out = list(ex.map(go, songs))
    json.dump(out, open(f'{OUT}/survey.json', 'w'), indent=1)
    print('all done', len(out))

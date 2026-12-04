#!/usr/bin/env python3
"""Compare a live capture (live.py log) with replay predictions and references.

    python3 tools/live/analyze_live.py pass1.log
    BAROFF=1 python3 tools/live/analyze_live.py pass1.log   # bar offset shares per 30 s

Needs, per song played: the suite's replay CSV (tools/audio_replay/captures/
rhythm/, made by rhythm_suite.py) and its committed reference
(tools/audio_replay/references/). Voice AUC needs Demucs vocal references
(VOICE_REFS, default captures/voice/ref/<song>.npz: on, vdb, adb, t); without
them the voice columns show "-".

Per song (the played segment only):
  lock_s     seconds from the song start to the first locked line with the right tempo
  bpm_right  share of lines locked within 4% of the reference tempo (x2 noted)
  on_beat    share of locked lines whose predicted beat is within 70 ms of a
             reference beat (one global latency fitted for live, one for replay)
  phrase     share of lines with the phrase known; bar_right: beat in bar vs
             the reference downbeats (chance 25%)
  drops      section changes in the segment
  voice AUC  vs the Demucs vocal stems; syllables a minute, vocal / non-vocal
  work       worst hop per line: p50 / max, lines over the 8,192 us hop
  render     lines where the cube's tempo is below 80% of the command board's
"""
import json, os, re, sys
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
AUDIO = os.path.join(os.path.dirname(HERE), 'audio_replay')
RHYTHM = os.path.join(AUDIO, 'captures', 'rhythm')   # Replay CSVs (rhythm_suite.py).
REFS = os.path.join(AUDIO, 'references')             # Committed beat_this references.
VOICE = os.environ.get('VOICE_REFS', os.path.join(AUDIO, 'captures', 'voice'))
KV = re.compile(r'(\w+)=([-\d.]+)')


def slug(path):
    base = os.path.splitext(os.path.basename(path))[0]
    return re.sub(r"[^a-z0-9]+", "_", base.lower()).strip("_")[:40]


def parse(path):
    songs, cur, pending = [], None, None
    for line in open(path):
        t, tag, rest = line.rstrip('\n').split(' ', 2)
        t = float(t)
        if tag == 'SONG':
            cur = dict(name=slug(rest), t0=t, adc=[], render=[], end=None)
            songs.append(cur)
        elif tag == 'END' and cur:
            cur['end'] = t
        elif tag == 'MARK' and rest == 'done' and cur and cur['end'] is None:
            cur['end'] = t  # Stopped early: keep the part that played.
        elif tag == 'C' and rest.startswith('ADC:'):
            pending = dict(t=t, **{k: float(v) for k, v in KV.findall(rest)})
        elif tag == 'C' and rest.startswith('Health:') and pending:
            pending.update({('h_' + k): float(v) for k, v in KV.findall(rest)})
        elif tag == 'C' and rest.startswith('Try:') and pending:
            d = dict(KV.findall(rest))
            m = re.search(r'Pair=(\d+)/(\d+) Phrase=(\d+)/(\d+)', rest)
            if not m or not all(k in d for k in ('Ms', 'Voice', 'Syl', 'Drops')):
                pending = None  # A line cut short in transmission.
                continue
            pending['Ms'] = float(d['Ms'])
            for k in ('Voice', 'Syl', 'Drops'):
                pending[k] = float(d[k])
            m = re.search(r'Pair=(\d+)/(\d+) Phrase=(\d+)/(\d+)', rest)
            pending['pair'], pending['pairc'], pending['phrase'], pending['phrasec'] = map(int, m.groups())
            pending['song'] = cur
            all_lines.append(pending)
            pending = None
        elif tag == 'R' and rest.startswith('Audio:') and cur:
            d = dict(KV.findall(rest))
            cur['render'].append((t, float(d.get('BPM', 0))))
    return songs


def onbeat_share(times, ref_beats, offset, tol=0.07):
    if len(times) == 0:
        return np.nan
    idx = np.clip(np.searchsorted(ref_beats, times + offset), 1, len(ref_beats) - 1)
    d = np.minimum(np.abs(ref_beats[idx] - (times + offset)), np.abs(ref_beats[idx - 1] - (times + offset)))
    return float(np.mean(d <= tol))


def bar_right(times, phrase, ref, offset):
    beats = np.array(ref['beats']); downs = np.array(ref['downbeats'])
    ok = n = 0
    for t, p in zip(times, phrase):
        if p > 7:
            continue
        i = int(np.argmin(np.abs(beats - (t + offset))))
        if abs(beats[i] - (t + offset)) > 0.1:
            continue
        j = np.searchsorted(downs, beats[i] + 1e-3) - 1
        if j < 0:
            continue
        k = int(np.sum((beats >= downs[j] - 1e-3) & (beats < beats[i] - 1e-3)))
        n += 1
        ok += (k % 4) == (p % 4)
    return ok / n if n else np.nan


def auc(score, pos, neg):
    s = np.concatenate([score[pos], score[neg]]); y = np.concatenate([np.ones(pos.sum()), np.zeros(neg.sum())])
    if y.sum() == 0 or y.sum() == len(y):
        return np.nan
    order = np.argsort(s, kind='mergesort'); ranks = np.empty(len(s)); ranks[order] = np.arange(1, len(s) + 1)
    return (ranks[y == 1].sum() - y.sum() * (y.sum() + 1) / 2) / (y.sum() * (len(y) - y.sum()))


def voice_ref(name, ts):
    path = os.path.join(VOICE, 'ref', name + '.npz')
    if not os.path.exists(path):  # No Demucs reference: voice columns show "-".
        none = np.zeros(len(ts), bool)
        return none, none
    r = np.load(path)
    var = r['vdb'] - r['adb']; loud = np.percentile(r['vdb'], 95)
    i = np.clip(np.searchsorted(r['t'], ts), 0, len(r['t']) - 1)
    neg = (~r['on']) & ((var < -20) | (r['vdb'] < loud - 30))
    return r['on'][i], neg[i]


all_lines = []
songs = parse(sys.argv[1])
# Board clock -> Mac clock: the earliest arrival bounds the serial delay.
ms = np.array([l['Ms'] for l in all_lines]) / 1000.0
mac = np.array([l['t'] for l in all_lines])
board_to_mac = np.min(mac - ms)

# Live rows: song time of each hop (before the audio latency, fitted below).
rows = {}
for l in all_lines:
    s = l['song']
    if s is None or s['end'] is None:
        continue
    st = l['Ms'] / 1000.0 + board_to_mac - s['t0']
    if st < 0 or st > s['end'] - s['t0']:
        continue
    rows.setdefault(s['name'], []).append(dict(l, st=st))
refs = {n: json.load(open(os.path.join(REFS, n + '.ref.json'))) for n in rows}


def beat_times(st, phase, bpm):
    return st - phase / 65536.0 * 60.0 / np.maximum(bpm, 1)


def live_beats(n):
    r = rows[n]
    locked = np.array([(int(x['Flags']) & 2) != 0 and x['BPM'] > 0 for x in r])
    st = np.array([x['st'] for x in r]); ph = np.array([x['Phase'] for x in r]); bpm = np.array([x['BPM'] for x in r])
    return beat_times(st, ph, bpm)[locked]


# One latency for the whole live chain (afplay, DAC, ADC, analysis).
grid = np.arange(-0.4, 0.8, 0.005)
live_scores = [np.mean([onbeat_share(live_beats(n), np.array(refs[n]['beats']), -g) for n in rows]) for g in grid]
live_lat = grid[int(np.argmax(live_scores))]

# Replay rows for the same segment.
rep = {}
for n in rows:
    seg = rows[n][-1]['st'] + 1
    a = np.genfromtxt(os.path.join(RHYTHM, n + '.csv'), delimiter=',', names=True)
    a = a[(a['t'] >= 0) & (a['t'] <= seg)]  # The suite's CSVs start with 8 s of silence (t < 0).
    rep[n] = a


# Playback start: shift each song's live clock so its loudness lines up with
# the replay's (afplay's start-up delay varies a little per song).
shift = {}
for n in rows:
    st = np.array([x['st'] for x in rows[n]]); vr = np.array([x['VRaw'] for x in rows[n]])
    a = rep[n]
    best = (-1, 0.0)
    for d in np.arange(-1.5, 1.5, 0.01):
        rv = np.interp(st - d, a['t'], a['volumeRaw'])
        ok = (st - d > 1)
        if ok.sum() < 20: continue
        c = np.corrcoef(vr[ok], rv[ok])[0, 1]
        if c > best[0]: best = (c, d)
    shift[n] = best[1]
    for x in rows[n]: x['st'] -= best[1]


def rep_beats(n):
    a = rep[n]; locked = ((a['flags'].astype(int) & 2) != 0) & (a['bpm'] > 0)
    # Sample every 0.5 s, as the live lines.
    keep = np.zeros(len(a), bool); keep[::61] = True
    m = locked & keep
    return beat_times(a['t'][m], a['phase'][m], a['bpm'][m])


rep_scores = [np.mean([onbeat_share(rep_beats(n), np.array(refs[n]['beats']), -g) for n in rows]) for g in grid]
rep_lat = grid[int(np.argmax(rep_scores))]

live_scores = [np.mean([onbeat_share(live_beats(n), np.array(refs[n]['beats']), -g) for n in rows]) for g in grid]
live_lat = grid[int(np.argmax(live_scores))]
print(f"Phase offset fitted: replay {rep_lat*1000:.0f} ms (used for both), live alone {live_lat*1000:.0f} ms")
print("Playback start shifts (s): " + ", ".join(f"{n[:12]} {shift[n]:+.2f}" for n in rows) + "\n")
live_lat = rep_lat
print("| song | ref BPM | lock s live/replay | BPM right live/replay | on beat live/replay | phrase known live/replay | bar right live/replay | drops live/replay | voice AUC live/replay | syll/min vocal/non live |")
print("|---|---|---|---|---|---|---|---|---|---|")
work_all = []
for n in rows:
    r = rows[n]; a = rep[n]; ref = refs[n]; tempo = ref['tempo']
    st = np.array([x['st'] for x in r]); bpm = np.array([x['BPM'] for x in r])
    locked = np.array([(int(x['Flags']) & 2) != 0 for x in r])
    right = locked & (np.abs(bpm / tempo - 1) < 0.04)
    lock_live = st[right][0] if right.any() else np.nan
    ar = ((a['flags'].astype(int) & 2) != 0) & (np.abs(a['bpm'] / tempo - 1) < 0.04)
    lock_rep = a['t'][ar][0] if ar.any() else np.nan
    keep = np.zeros(len(a), bool); keep[::61] = True
    ob_l = onbeat_share(live_beats(n), np.array(ref['beats']), -live_lat)
    ob_r = onbeat_share(rep_beats(n), np.array(ref['beats']), -rep_lat)
    ph = np.array([x['phrase'] for x in r])
    lb_t = beat_times(st, np.array([x['Phase'] for x in r]), bpm)
    # Phrase of the predicted beat: the line's phrase is the current beat's.
    br_l = bar_right(lb_t[locked], ph[locked], ref, -live_lat)
    aph = a['beatInPhrase'].astype(int)
    al = ((a['flags'].astype(int) & 2) != 0) & keep
    br_r = bar_right(beat_times(a['t'][al], a['phase'][al], a['bpm'][al]), aph[al], ref, -rep_lat)
    drops_l = int(np.sum(np.diff([x['Drops'] for x in r]) % 256 > 0))
    drops_r = int(np.sum(np.diff(a['sectionCount']) % 256 > 0))
    v = np.array([x['Voice'] for x in r]); on, neg = voice_ref(n, st)
    va = auc(v, on, neg)
    on_r, neg_r = voice_ref(n, a['t'][keep]); vr = auc(a['voice'][keep], on_r, neg_r)
    syl = np.array([x['Syl'] for x in r]); d = np.diff(syl) % 256; dt = np.diff(st)
    sv = d[on[1:]].sum() / max(1e-9, dt[on[1:]].sum()) * 60; sn = d[neg[1:]].sum() / max(1e-9, dt[neg[1:]].sum()) * 60
    if not on.any():
        sv = sn = float('nan')  # No voice reference.
    work_all += [x['h_Work'] for x in r if 'h_Work' in x]
    f = lambda x: '-' if x != x else f"{x:.0f}"
    p = lambda x: '-' if x != x else f"{100*x:.0f}%"
    print(f"| {n[:26]} | {tempo:.0f} | {f(lock_live)} / {f(lock_rep)} | {p(right.mean())} / {p(ar[keep].mean())} | "
          f"{p(ob_l)} / {p(ob_r)} | {p(np.mean(ph < 8))} / {p(np.mean(aph[keep] < 8))} | {p(br_l)} / {p(br_r)} | "
          f"{drops_l} / {drops_r} | {'-' if va != va else f'{va:.2f}'} / {'-' if vr != vr else f'{vr:.2f}'} | {f(sv)} / {f(sn)} |")
w = np.array(work_all)
print(f"\nWork per line: median {np.median(w):.0f} us, p95 {np.percentile(w,95):.0f}, max {w.max():.0f}; "
      f"{np.mean(w > 8192)*100:.1f}% of lines had a hop over 8,192 us")
errs = [x.get('h_readErrors', 0) for x in all_lines]; sps = [x.get('h_samples', 0) for x in all_lines]
print(f"readErrors max {max(errs):.0f}")
print("\nRender tempo vs command tempo (song segments):")
for s in songs:
    if s['name'] not in rows:
        continue
    cmd = [(x['t'], x['BPM'], (int(x['Flags']) & 2) != 0) for x in all_lines if x['song'] is s]
    low = 0; total = 0; worst = None
    for t, b in s['render']:
        c = [x for x in cmd if abs(x[0] - t) < 0.3]
        if not c or not c[0][2] or c[0][1] <= 0:
            continue
        total += 1
        if b < 0.8 * c[0][1]:
            low += 1; worst = min(worst or 1e9, b)
    print(f"  {s['name'][:30]}: cube tempo under 80% of the command's while locked on {low}/{total} lines"
          + (f" (lowest {worst:.0f})" if worst else ''))

if os.environ.get('DETAIL'):
    for n in rows:
        r = rows[n]; ref = np.array(refs[n]['beats']); per = 60 / refs[n]['tempo']
        st = np.array([x['st'] for x in r]); bpm = np.array([x['BPM'] for x in r]); ph = np.array([x['Phase'] for x in r])
        locked = np.array([(int(x['Flags']) & 2) != 0 for x in r])
        bt = beat_times(st, ph, bpm)[locked] - rep_lat; tt = st[locked]
        i = np.clip(np.searchsorted(ref, bt), 1, len(ref) - 1)
        near = np.where(np.abs(ref[i] - bt) < np.abs(ref[i - 1] - bt), ref[i], ref[i - 1])
        err = (bt - near) / per
        parts = []
        for a in range(0, 150, 30):
            m = (tt >= a) & (tt < a + 30)
            if m.any():
                parts.append(f"{a}-{a+30}s {np.mean(np.abs(err[m]) * per <= 0.07):.0%} ({np.median(err[m]):+.2f})")
        print(f"{n[:22]}: on beat by 30 s (median error in beats): " + "; ".join(parts))

if os.environ.get('BAROFF'):
    # Bar offset (cube beat-in-bar minus true beat-in-bar, mod 4) per 30 s.
    def bar_offsets(times, phrase, ref, offset):
        beats = np.array(ref['beats']); downs = np.array(ref['downbeats']); out = []
        for t, p in zip(times, phrase):
            if p > 7:
                continue
            i = int(np.argmin(np.abs(beats - (t + offset))))
            if abs(beats[i] - (t + offset)) > 0.1:
                continue
            j = np.searchsorted(downs, beats[i] + 1e-3) - 1
            if j < 0:
                continue
            k = int(np.sum((beats >= downs[j] - 1e-3) & (beats < beats[i] - 1e-3)))
            out.append((t, (p - k) % 4))
        return out
    for n in rows:
        r = rows[n]; ref = refs[n]
        st = np.array([x['st'] for x in r]); bpm = np.array([x['BPM'] for x in r])
        locked = np.array([(int(x['Flags']) & 2) != 0 for x in r])
        ph = np.array([x['phrase'] for x in r])
        lb_t = beat_times(st, np.array([x['Phase'] for x in r]), bpm)
        offs = bar_offsets(lb_t[locked], ph[locked], ref, -live_lat)
        parts = []
        for a in range(0, 160, 30):
            o = [k for t, k in offs if a <= t < a + 30]
            if o:
                h = np.bincount(o, minlength=4) / len(o)
                parts.append(f"{a}-{a+30}s " + "/".join(f"{x:.0%}" for x in h))
        print(f"{n[:22]}: bar offset 0/1/2/3 share by 30 s: " + "; ".join(parts))

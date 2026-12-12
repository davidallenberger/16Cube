"""Per-routine current estimate for the 16^3 BurnCube from render_replay logs.

Each frame row has red/green/blue = mean channel value 0..1 over 4096 voxels.
Current = 4096 * (r*mR + g*mG + b*mB) mA * 64/255 (FastLED brightness),
with each model's per-color mA scaled so full white = 60 mA per bulb.
"""
import csv, glob, os, sys
from collections import defaultdict

N = 4096
BRIGHT = 64 / 255
MODELS = {  # mA per color at full, full white = 60 mA
    "even": (20.0, 20.0, 20.0),
    "fastled": tuple(v * 60 / 42 for v in (16, 11, 15)),
    "blue": (15.0, 20.0, 25.0),
}
FULL_WHITE_A = N * 60 * BRIGHT / 1000          # 61.7 A
CAP_A = 53.5                                    # 12 A at the wall
IDLE_A = N * 1.0 / 1000                         # ~1 mA per dark chip, assumed

def amps(r, g, b, m):
    return N * (r * m[0] + g * m[1] + b * m[2]) * BRIGHT / 1000

def wall(a):  # DC amps at 24 V -> AC amps at 120 V, 94% eff, PF 0.95
    return (a + IDLE_A) * 24 / 0.94 / (120 * 0.95)

import re

def card_name(banner):
    """Ambient banner -> card name, e.g. 'Scene: Tartan' or 'Shape: Box'."""
    m = re.search(r"(Scene|Shape): *([^|]+?) *\|", banner)
    if m:
        return f"{m.group(1)}: {m.group(2)}"
    return "Palette audition" if banner.startswith("Palette audition") else banner[:40]

rows = defaultdict(lambda: defaultdict(list))
worst_variant = {}  # card -> (amps, banner) of its brightest frame
paths = [sys.argv[1]] if sys.argv[1].endswith(".csv") else glob.glob(os.path.join(sys.argv[1], "*.csv"))
for path in paths:
    file_name = os.path.basename(path).rsplit("__", 1)[0].replace("_", " ").strip()
    with open(path) as f:
        for r in csv.DictReader(f):
            name = card_name(r["card"]) if "card" in r else file_name
            rgb = float(r["red"]), float(r["green"]), float(r["blue"])
            for k, m in MODELS.items():
                a = amps(*rgb, m)
                rows[name][k].append(a)
                if "card" in r and (name not in worst_variant or a > worst_variant[name][0]):
                    worst_variant[name] = (a, r["card"])

def pct(v, q):
    v = sorted(v); return v[min(len(v) - 1, int(q * len(v)))]

out = []
out.append(f"Full white at 64 = {FULL_WHITE_A:.1f} A DC; cap for 12 A wall = {CAP_A} A DC; "
           f"idle allowance {IDLE_A:.1f} A not included below.\n")
out.append("| Routine | Mean A (even) | 99th % A (even) | Peak A even / FastLED / blue | Peak % of full white (worst model) | Peak wall A (worst) | Frames over cap |")
out.append("| --- | --- | --- | --- | --- | --- | --- |")
order = sorted(rows, key=lambda n: -max(max(rows[n][k]) for k in MODELS))
for n in order:
    e = rows[n]["even"]
    peaks = {k: max(rows[n][k]) for k in MODELS}
    worst = max(peaks.values())
    over = max(sum(1 for a in rows[n][k] if a > CAP_A) for k in MODELS)
    out.append(f"| {n} | {sum(e)/len(e):.1f} | {pct(e, .99):.1f} | "
               f"{peaks['even']:.1f} / {peaks['fastled']:.1f} / {peaks['blue']:.1f} | "
               f"{100*worst/FULL_WHITE_A:.0f}% | {wall(worst):.1f} | {over} of {len(e)} |")
if worst_variant:
    out.append("\nBrightest variant of the top cards:")
    for n in order[:8]:
        out.append(f"- {n}: {worst_variant[n][0]:.1f} A -- {' '.join(worst_variant[n][1].split())}")
print("\n".join(out))

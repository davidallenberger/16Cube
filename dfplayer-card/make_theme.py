"""Make the Tetris background tune for the DFPlayer card (folder 02).

The melody is "Korobeiniki", a Russian folk song from the 1860s. The
arrangement and sounds are made here; nothing is copied from any game.

    python3 make_theme.py 001.mp3      (needs lame)
"""

import array
import math
import subprocess
import sys

RATE = 44100
BEAT = 60 / 144
SEMITONE = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}

# (note, beats); "-" is a rest. Eight bars of 4/4.
MELODY = [
    ("E5", 1), ("B4", .5), ("C5", .5), ("D5", 1), ("C5", .5), ("B4", .5),
    ("A4", 1), ("A4", .5), ("C5", .5), ("E5", 1), ("D5", .5), ("C5", .5),
    ("B4", 1.5), ("C5", .5), ("D5", 1), ("E5", 1),
    ("C5", 1), ("A4", 1), ("A4", 1), ("-", 1),
    ("-", .5), ("D5", 1), ("F5", .5), ("A5", 1), ("G5", .5), ("F5", .5),
    ("E5", 1.5), ("C5", .5), ("E5", 1), ("D5", .5), ("C5", .5),
    ("B4", 1), ("B4", .5), ("C5", .5), ("D5", 1), ("E5", 1),
    ("C5", 1), ("A4", 1), ("A4", 1), ("-", 1),
]
CHORDS = [("E2", "E3 G3 B3"), ("A2", "A3 C4 E4"), ("E2", "E3 G3 B3"), ("A2", "A3 C4 E4"),
          ("D2", "D3 F3 A3"), ("C2", "C3 E3 G3"), ("E2", "E3 G3 B3"), ("A2", "A3 C4 E4")]
SCALE = [9, 11, 0, 2, 4, 5, 7]  # A minor, for the harmony a third below


def midi(name):
    return 12 * (int(name[-1]) + 1) + SEMITONE[name[0]]


def third_below(note):
    steps = 0
    while steps < 2:
        note -= 1
        steps += note % 12 in SCALE
    return note


def add(buf, start, beats, note, level, partials, decay):
    n0, n = int(start * BEAT * RATE), int(beats * BEAT * RATE)
    f = 440 * 2 ** ((note - 69) / 12)
    parts = [(2 * math.pi * f * k / RATE, a) for k, a in partials if f * k < 9000]
    for i in range(n):
        t = i / RATE
        env = min(1, i / 180, (n - i) / 500) * math.exp(-decay * t)
        buf[(n0 + i) % len(buf)] += level * env * sum(a * math.sin(w * i) for w, a in parts)


REED = [(1, 1), (2, .25), (3, .4), (4, .12), (5, .18), (7, .08)]
PLUCK = [(1, 1), (2, .5), (3, .25), (4, .12)]
BASS = [(1, 1), (2, .6), (3, .3), (4, .15)]

# Six passes: (melody octave, harmony, off-beat chords, running notes)
PASSES = [(0, 0, 0, 0), (0, 0, 1, 0), (0, 1, 1, 0), (-12, 0, 0, 1), (0, 0, 1, 1), (0, 1, 1, 1)]


def main(out):
    buf = array.array("d", bytes(8 * round(len(PASSES) * 32 * BEAT * RATE)))
    for p, (octave, harmony, chords, runs) in enumerate(PASSES):
        at = p * 32
        for name, beats in MELODY:
            if name != "-":
                note = midi(name) + octave
                add(buf, at, beats * .92, note, .30, REED, 1.2)
                if harmony:
                    add(buf, at, beats * .92, third_below(note), .15, REED, 1.2)
            at += beats
        for bar, (root, triad) in enumerate(CHORDS):
            at = p * 32 + bar * 4
            notes = [midi(n) for n in triad.split()]
            for beat in range(4):
                low = midi(root) + (0 if beat % 2 == 0 else 7)
                add(buf, at + beat, .8, low, .34, BASS, 4)
                if chords:
                    for n in notes:
                        add(buf, at + beat + .5, .35, n + 12, .07, PLUCK, 9)
            if runs:
                for i in range(16):
                    add(buf, at + i / 4, .24, notes[(0, 1, 2, 1)[i % 4]] + 12, .10, PLUCK, 10)
    peak = max(abs(v) for v in buf)
    pcm = array.array("h", (int(29000 * math.tanh(1.6 * v / peak) / math.tanh(1.6)) for v in buf))
    subprocess.run(["lame", "--quiet", "-r", "-s", "44.1", "--bitwidth", "16", "--little-endian",
                    "-m", "m", "-b", "128", "-", out], input=pcm.tobytes(), check=True)
    print("%s: %.1f s" % (out, len(buf) / RATE))


if __name__ == "__main__":
    main(sys.argv[1])

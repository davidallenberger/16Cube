#!/usr/bin/env python3
"""Packs the piano's recordings for the cube's flash: render-board/web/piano.bin.

The recordings are the FreePats project's "Upright piano KW" (small, 2019-07-03),
a Kawai upright recorded by Gonzalo and Roberto. Public domain (CC0), so the
pack is in git: https://freepats.zenvoid.org/Piano/acoustic-grand-piano.html
The WAV files are read from ~/cubina-sounds/piano (A4.wav and so on).

A few notes are enough: the page plays the nearest one a little faster or
slower. Needs ffmpeg and numpy. After a change, rename /piano1.bin in
WebRemote.cpp and TouchPadPage.h, since browsers keep it for a year.
"""

import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from game_sounds import make_pack  # noqa: E402
from pack_game_sounds import ROOT, mp3, samples  # noqa: E402

FOLDER = os.path.expanduser("~/cubina-sounds/piano")
KEYS = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
NOTES = [24, 30, 35, 42, 47, 51, 57, 63, 69, 75, 81, 87, 93, 99, 107]
LONGEST = 3.0  # seconds; the end fades out
QUIET = 10 ** (-52 / 20)  # what is softer than this at the end is cut


def cents_off(a, rate, note):
    """How far the recording is from the note, from its first few overtones."""
    want = 440 * 2 ** ((note - 69) / 12)
    part = a[int(.05 * rate):int(.05 * rate) + rate]
    size = 1 << 19
    power = np.abs(np.fft.rfft(part * np.hanning(len(part)), size))
    best = max(np.arange(-60, 61), key=lambda c: sum(
        np.log(1e-9 + power[int(round(want * 2 ** (c / 1200) * k * size / rate))])
        for k in (1, 2, 3) if want * k < rate / 2.2))
    return int(best)


# off in the pack: how much the page corrects, most of what is measured. Every
# piano is tuned a little low in the bass and high in the treble.
def main():
    data, notes = b"", []
    for note in NOTES:
        name = KEYS[note % 12] + str(note // 12 - 1)
        a, rate = samples(os.path.join(FOLDER, name + ".wav"))
        off = cents_off(a / 32768, rate, note)
        window = rate // 20
        loud = np.sqrt(np.convolve((a / 32768) ** 2, np.ones(window) / window, "same"))
        a = a[:min(int(LONGEST * rate), int(np.nonzero(loud > QUIET)[0][-1]))].copy()
        tail = int(len(a) * .35)
        a[-tail:] *= np.cos(np.linspace(0, np.pi / 2, tail)) ** 2
        clip = mp3(a * .9, rate, 32 if note < 50 else 40)
        notes.append({"n": note, "at": len(data), "size": len(clip), "off": round(off * .65)})
        data += clip
        print("%-4s %.1f s %5d bytes, %+d cents" % (name, len(a) / rate, len(clip), off))
    pack = make_pack({"notes": notes}, data)
    with open(os.path.join(ROOT, "web", "piano.bin"), "wb") as f:
        f.write(pack)
    print("%d notes, %d KB" % (len(notes), len(pack) // 1024))


if __name__ == "__main__":
    main()

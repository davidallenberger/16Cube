#!/usr/bin/env python3
"""Packs the game sounds for the cube's flash: render-board/web/game_sounds.bin.

Run it after changing a recording or the list in render-board/src/GameSound.h.
Needs ffmpeg and numpy. The recordings and the pack stay out of git.

Every sound is a small MP3. MP3 adds a little silence at both ends, so a
sound that repeats is stored longer than one round and the page loops a stretch
in the middle, exactly one round long (loop: start and end in seconds).
"""

import os
import subprocess
import sys
import tempfile
import wave

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from game_sounds import make_pack, names  # noqa: E402

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "render-board")
ARCADE, OURS = os.path.expanduser("~/mame"), os.path.expanduser("~/cubina-sounds")
PAC, FROG = ARCADE + "/pacman-sounds/", ARCADE + "/frogger-sounds/"
ARK, TET = ARCADE + "/arkanoid-sounds/", ARCADE + "/atetris-sounds/"

# name: (file, loudness, kind). A tune is played alone: the background waits
# for its end, and a second tune follows it.
ONCE, LOOP, SONG, TUNE = "once", "loop", "song", "tune"
SOUNDS = {
    "PacOpening": (PAC + "opening_tune.wav", .8, TUNE), "PacWaka": (PAC + "waka.wav", .6, ONCE),
    "PacPower": (PAC + "power_pellet.wav", .45, LOOP), "PacEyes": (PAC + "eyes_going_home.wav", .45, LOOP),
    "PacEatGhost": (PAC + "eat_ghost.wav", .8, ONCE), "PacDeath": (PAC + "death.wav", .8, TUNE),
    "FrogOpening": (FROG + "opening_music.wav", .7, TUNE), "FrogMusic": (FROG + "background_music.wav", .4, SONG),
    "FrogHop": (FROG + "hop.wav", .8, ONCE), "FrogSquashed": (FROG + "squashed_by_a_car.wav", .8, ONCE),
    "FrogSplash": (FROG + "splash.wav", .8, ONCE), "FrogNew": (FROG + "new_frog_jingle.wav", .7, TUNE),
    "FrogGameOver": (FROG + "game_over_music.wav", .7, TUNE),
    "BreakoutStart": (ARK + "round_start_tune.wav", .7, TUNE), "BreakoutPaddle": (ARK + "ball_hits_the_paddle.wav", .7, ONCE),
    "BreakoutBrick": (ARK + "ball_breaks_a_brick.wav", .7, ONCE), "BreakoutLost": (ARK + "ball_lost.wav", .7, ONCE),
    # A copy of dfplayer-card/tetris_folk_tune.mp3, our own (owner's choice, 2026-12-26).
    # Three of its six rounds (CUT): half the flash, and nothing breaks off.
    "TetrisMusic": (OURS + "/tetris_music.mp3", .35, SONG),
    # The arcade's landing buzz was "terrible"; the owner chose a puff of air (2026-12-26).
    "TetrisLand": (OURS + "/tetris_landing/J_puff_of_air.wav", .6, ONCE), "TetrisRows": (TET + "rows_drop_away.wav", .8, ONCE),
    "TetrisOver": (TET + "game_over.wav", .8, ONCE),
    "FifteenShuffle": (OURS + "/fifteen/shuffle.wav", .7, ONCE), "FifteenStuck": (OURS + "/fifteen/cannot_move.wav", .7, ONCE),
    "FifteenSolved": (OURS + "/fifteen/solved.wav", .7, ONCE),
    "MergeMove": (OURS + "/2048/tiles_move.wav", .6, ONCE), "MergeOver": (OURS + "/2048/game_over.wav", .7, ONCE),
}
SNAKE = OURS + "/snake/"  # make_snake.py there: our own
SOUNDS.update({
    "SnakeStart": (SNAKE + "start.wav", .6, TUNE), "SnakeMusic": (SNAKE + "music.wav", .3, SONG),
    "SnakeTurn": (SNAKE + "turn.wav", .25, ONCE), "SnakeDie": (SNAKE + "die.wav", .7, ONCE),
})
SOUNDS.update({"SnakeEat%d" % i: (SNAKE + "eat_%d.wav" % i, .7, ONCE) for i in range(1, 9)})
SOUNDS.update({"PacSiren%d" % i: (PAC + "siren_%d.wav" % i, .35, LOOP) for i in range(1, 6)})
SOUNDS.update({"FifteenSlide%d" % i: (OURS + "/fifteen/slide_%d.wav" % i, .7, ONCE) for i in range(1, 6)})
SOUNDS.update({"Merge%d" % 2 ** p: (OURS + "/2048/merge_%04d.wav" % 2 ** p, .7, ONCE) for p in range(2, 14)})
SOUNDS.update({"RubiksTurn%d" % i: (OURS + "/rubiks/turn_%02d.wav" % i, .8, ONCE) for i in range(1, 11)})


# The part of a song that is used, in seconds.
CUT = {"TetrisMusic": (80 / 6, 4 * 80 / 6)}


def samples(path):
    if not path.endswith(".wav"):
        raw = subprocess.run(["ffmpeg", "-v", "error", "-i", path, "-ac", "1", "-ar", "48000", "-f", "s16le", "-"],
                             capture_output=True, check=True).stdout
        return np.frombuffer(raw, "<i2").astype(float), 48000
    with wave.open(path) as w:
        a = np.frombuffer(w.readframes(w.getnframes()), "<i2").reshape(-1, w.getnchannels()).mean(1)
        return a, w.getframerate()


def leveled(a, rate, level):
    """The loudest tenth of a second at the same loudness for all, times level."""
    a = a / 32768
    window = max(1, rate // 10)
    power = np.convolve(a ** 2, np.ones(window) / window, "same" if len(a) > window else "full").max()
    a = a * level * .25 / np.sqrt(power)
    return a * min(1, .95 / np.abs(a).max()) * 32767


def mp3(a, rate, kbps):
    # To a file, not a pipe: only then does the MP3 say how much silence it adds.
    with tempfile.TemporaryDirectory() as folder:
        out = os.path.join(folder, "clip.mp3")
        subprocess.run(["ffmpeg", "-v", "error", "-f", "s16le", "-ar", str(rate), "-ac", "1", "-i", "-",
                        "-map_metadata", "-1", "-id3v2_version", "0", "-ar", "32000", "-b:a", "%dk" % kbps, out],
                       input=a.astype("<i2").tobytes(), check=True)
        with open(out, "rb") as f:
            return f.read()


def main():
    wanted = names(os.path.join(ROOT, "src", "GameSound.h"))
    if set(wanted) != set(SOUNDS):
        sys.exit("GameSound.h and this script differ: %s" % sorted(set(wanted) ^ set(SOUNDS)))
    missing = [SOUNDS[n][0] for n in wanted if not os.path.isfile(SOUNDS[n][0])]
    if missing:
        sys.exit("Missing recordings:\n" + "\n".join(missing))
    data, sounds = b"", []
    for name in wanted:
        path, level, kind = SOUNDS[name]
        a, rate = samples(path)
        if name in CUT:
            a = a[round(CUT[name][0] * rate):round(CUT[name][1] * rate)]
        a = leveled(a, rate, level)
        entry = {"at": len(data)}
        seconds = len(a) / rate
        if kind in (LOOP, SONG):
            extra = min(len(a), round(.3 * rate))
            a = np.concatenate([a[-extra:], a, a[:extra]])
            entry["loop"] = [round(extra / rate, 5), round(extra / rate + seconds, 5)]
        if kind == TUNE:
            entry["tune"] = round(seconds, 3)
        clip = mp3(a, rate, 40 if kind == SONG else 56)
        entry["size"] = len(clip)
        data += clip
        sounds.append(entry)
    pack = make_pack({"names": wanted, "sounds": sounds}, data)
    out = os.path.join(ROOT, "web", "game_sounds.bin")
    with open(out, "wb") as f:
        f.write(pack)
    print("%d sounds, %d KB" % (len(sounds), len(pack) // 1024))


if __name__ == "__main__":
    main()

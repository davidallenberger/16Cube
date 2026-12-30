"""Game sounds: the packer knows every sound the games can ask for, and the
pack's index survives the trip. Needs no recordings."""
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(ROOT, "tools"))
from game_sounds import make_pack, names, read_index  # noqa: E402

SRC = os.path.join(ROOT, "render-board", "src")
wanted = names(os.path.join(SRC, "GameSound.h"))
assert len(wanted) == len(set(wanted)) > 50 and wanted[0] == "PacOpening", wanted

# The packer's own table, read as text: it needs numpy, this test does not.
with open(os.path.join(ROOT, "tools", "pack_game_sounds.py")) as f:
    text = f.read()
known = set(re.findall(r'"(\w+)": \((?:PAC|FROG|ARK|TET|OURS|SNAKE)', text))
for first, last, stem in ((1, 5, "PacSiren"), (1, 5, "FifteenSlide"), (1, 10, "RubiksTurn"), (1, 8, "SnakeEat")):
    known |= {stem + str(i) for i in range(first, last + 1)}
known |= {"Merge%d" % 2 ** p for p in range(2, 14)}
assert known == set(wanted), known ^ set(wanted)

for data in (b"", b"abc" * 9):
    index = {"names": wanted, "sounds": [{"at": 0, "size": len(data)}]}
    pack = make_pack(index, data)
    back, at = read_index(pack)
    assert back == index and pack[at:] == data

# The recordings are not ours to publish.
with open(os.path.join(ROOT, ".gitignore")) as f:
    assert "render-board/web/game_sounds.bin" in f.read().split("\n")
print("Game sounds: list, packer and pack agree: OK")

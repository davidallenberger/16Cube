"""Puts the game sounds in flash, if this computer has them.

The pack, render-board/web/game_sounds.bin, is not in git: it holds recordings
that are not ours to publish. tools/pack_game_sounds.py makes it. Without one
an empty pack is made here, and the games are silent. A pack that does not
match the list in GameSound.h stops the build, since every sound would be the
wrong one.
"""

import json
import os
import re


def names(header):
    with open(header, encoding="utf-8") as f:
        block = f.read().split("#define CUBINA_GAME_SOUNDS(X)")[1].split("\n\n")[0]
    return re.findall(r"X\((\w+)\)", block)


def make_pack(index, data):
    head = json.dumps(index, separators=(",", ":")).encode()
    head += b" " * (-len(head) % 4)
    return len(head).to_bytes(4, "little") + head + data


def read_index(pack):
    size = int.from_bytes(pack[:4], "little")
    return json.loads(pack[4:4 + size]), 4 + size


def configure(env):
    from SCons.Errors import UserError
    project = env.subst("$PROJECT_DIR")
    path = os.path.join(project, "web", "game_sounds.bin")
    if not os.path.isfile(path):
        with open(path, "wb") as f:
            f.write(make_pack({"names": [], "sounds": []}, b""))
    with open(path, "rb") as f:
        packed = read_index(f.read())[0]["names"]
    if packed and packed != names(os.path.join(project, "src", "GameSound.h")):
        raise UserError("Game sounds: the list in GameSound.h changed; run tools/pack_game_sounds.py")
    print("Game sounds: %s" % ("%d packed" % len(packed) if packed else "none on this computer, games are silent"))


if "Import" in globals():  # run by PlatformIO, not by the test
    Import("env")  # noqa: F821
    configure(env)  # noqa: F821

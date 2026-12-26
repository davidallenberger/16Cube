"""Every upload also blanks the saved messages (owner, 2026-12-23).

The remote builds keep the messages sent to the cube in the data partition
that nothing else uses (docs/ideas/WEB_REMOTE.md). Erased flash is all 0xFF,
so writing that over the whole partition with each flash deletes them. The
address is also checked on the cube (SavedMessages in WebRemote.cpp).
"""

import os

Import("env")  # noqa: F821

OFFSET, SIZE = 0x310000, 0xE0000

blank = os.path.join(env.subst("$BUILD_DIR"), "blank_saved_messages.bin")  # noqa: F821
if not os.path.isfile(blank) or os.path.getsize(blank) != SIZE:
    os.makedirs(os.path.dirname(blank), exist_ok=True)
    with open(blank, "wb") as f:
        f.write(b"\xff" * SIZE)
env.Append(FLASH_EXTRA_IMAGES=[(hex(OFFSET), blank)])  # noqa: F821

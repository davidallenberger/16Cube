#!/usr/bin/env python3
"""Read the desktop cube's log over USB without restarting it (2026-12-26).

    ~/.platformio/penv/bin/python tools/cube_log.py [seconds] [--save FILE] [--command]

The render board is always logging; this only listens. The line to look for is
HEALTH, every 5 s: seconds since power-up, frames a second and memory.
--command listens to the command board instead. Desktop only: the BurnCube's
board cannot be read this way.

Opening the port raises both control lines, which does nothing. Letting go of
DTR before RTS would restart the board, so the order below matters. Never use
esptool to look for the board first: it always restarts it.
"""
import argparse
import sys
import termios
import time

import serial
from serial.tools import list_ports

def open_board(place="0-1.3"):
    """The board in this hub socket (HARDWARE.md), opened without a restart."""
    found = [p.device for p in list_ports.comports() if p.location == place]
    if len(found) != 1:
        sys.exit("No board in hub socket %s. Is the hub plugged in?" % place)
    port = serial.Serial(found[0], 115200, timeout=0.2, exclusive=True)
    mode = termios.tcgetattr(port.fd)
    mode[2] &= ~termios.HUPCL  # closing the port must not touch the lines either
    termios.tcsetattr(port.fd, termios.TCSANOW, mode)
    port.rts = False
    port.dtr = False
    return port


def lines(port, seconds):
    """(seconds since the start, text) of each line until the time is up."""
    start, rest = time.time(), b""
    while time.time() - start < seconds:
        rest += port.read(max(1, port.in_waiting))
        *whole, rest = rest.split(b"\n")
        for raw in whole:
            yield time.time() - start, raw.decode(errors="replace").rstrip()


def main():
    ap = argparse.ArgumentParser(description="Read the desktop cube's log without restarting it.")
    ap.add_argument("seconds", nargs="?", type=float, default=20)
    ap.add_argument("--save", metavar="FILE", help="also write the log to this file")
    ap.add_argument("--command", action="store_true", help="the command board, not the render board")
    args = ap.parse_args()
    out = open(args.save, "w") if args.save else None
    port = open_board("0-1.4" if args.command else "0-1.3")
    try:
        for at, text in lines(port, args.seconds):
            line = "%8.3f  %s" % (at, text)
            print(line, flush=True)
            if out:
                print(line, file=out, flush=True)
    except KeyboardInterrupt:
        pass
    finally:
        port.close()


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Play every animation on the desktop cube and time its frames (2026-12-26).

    ~/.platformio/penv/bin/python tools/cube_survey.py [--seconds 16] [--cards 3,17] [--save FILE]

Over USB, without a restart; needs the esp32dev_remote firmware. Takes over
from random play and gives it back at the end. All cards take about 23 min.
Per card: frames a second (average, slowest second), then milliseconds a
frame: draw = the card's own work and waits, send = the LEDs, idle = the 60 a
second limit, worst = the longest single frame. Cards under 30 are played
twice more at the end, because many draw a different version each time.
"""
import argparse
import re

from cube_log import lines, open_board

ap = argparse.ArgumentParser(description="Time every animation on the desktop cube.")
ap.add_argument("--seconds", type=float, default=16, help="per card; the first is not counted")
ap.add_argument("--cards", help="deck numbers, such as 3,17; default all")
ap.add_argument("--save", metavar="FILE", help="also write one tab-separated line per showing")
args = ap.parse_args()

port = open_board()
out = open(args.save, "w") if args.save else None
TIME = re.compile(r"TIME fps=([\d.]+) draw=([\d.]+) idle=([\d.]+) send=([\d.]+) worst=([\d.]+)")
CARD = re.compile(r"\[(\d+)/(\d+)\] Concept: \d+ \| (.*)")
total = 0


def say(text):
    port.write(b"\n" + text.encode() + b"\n")


def play(card):
    """Average and lowest fps of one showing; None if the card never came up."""
    global total
    say("go:%d" % card)
    title, seen, skip = "", [], 1
    for _, text in lines(port, args.seconds + 1.5):
        m = CARD.search(text)
        if m:
            total = int(m[2])
            if int(m[1]) == card:
                title, seen, skip = re.sub(r"\s+", " ", m[3]), [], 1
            continue
        m = TIME.search(text)
        if m and title:
            if skip:  # this second still holds part of the last card
                skip -= 1
            else:
                seen.append([float(x) for x in m.groups()])
    if not seen:
        print("%3d  no answer" % card, flush=True)
        return None
    n = len(seen)
    fps, draw, idle, send = (sum(s[i] for s in seen) / n for i in range(4))
    low, worst = min(s[0] for s in seen), max(s[4] for s in seen)
    print("%3d  fps %4.1f  low %4.1f | draw %5.1f  send %4.1f  idle %4.1f  worst %5.0f | %s"
          % (card, fps, low, draw, send, idle, worst, title[:110]), flush=True)
    if out:
        print("%d\t%.1f\t%.1f\t%.1f\t%.1f\t%.1f\t%.0f\t%s" % (card, fps, low, draw, send, idle, worst, title),
              file=out, flush=True)
    return low


try:
    say("manage")
    say("time:1")
    if args.cards:
        for card in map(int, args.cards.split(",")):
            play(card)
    else:
        slow, card = [], 1
        while card == 1 or card <= total:
            low = play(card)
            if low is not None and low < 30:
                slow.append(card)
            card += 1
        print("Again, twice: %s" % slow, flush=True)
        for _ in range(2):
            for card in slow:
                play(card)
finally:
    say("time:0")
    say("guest")
    port.close()

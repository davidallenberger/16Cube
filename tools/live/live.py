#!/usr/bin/env python3
"""Live pass: play songs from the Mac's headphone jack into the cube and log
both boards' serial output with Mac timestamps (2026-12-04).

    ~/.platformio/penv/bin/python tools/live/live.py OUT.log SECONDS GAP "switch cmds" song1 song2 ...
    CARD_EVERY=15 ~/.platformio/penv/bin/python tools/live/live.py ...   # next card every 15 s

Then: python3 tools/live/analyze_live.py OUT.log (see its docstring).

The PlatformIO Python has pyserial. Ports: the two CP210x adapters, the
command board on USB location ...0-1.4 and the render board on ...0-1.3
(this Mac's hub); set CUBE_COMMAND_PORT / CUBE_RENDER_PORT to override.
Opening the command port reboots that board, so it sends "mode adc" if no
ADC lines arrive. Switch cmds (e.g. "phrase on;voice off") are sent to the
command board before each song. Mac output volume is set to 56 while
playing (the cable profile's level) and restored afterwards. Log lines:
"<seconds> C|R|SEND|SONG|END|MARK <text>".
"""
import os, subprocess, sys, threading, time
import serial, serial.tools.list_ports

out_path, seconds, gap, switches = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), sys.argv[4]
songs = sys.argv[5:]
ports = {}
for p in serial.tools.list_ports.comports():
    if (p.vid, p.pid) == (0x10C4, 0xEA60):
        if (p.location or '').endswith('0-1.4'): ports['C'] = p.device
        if (p.location or '').endswith('0-1.3'): ports['R'] = p.device
if os.environ.get('CUBE_COMMAND_PORT'): ports['C'] = os.environ['CUBE_COMMAND_PORT']
if os.environ.get('CUBE_RENDER_PORT'): ports['R'] = os.environ['CUBE_RENDER_PORT']
assert 'C' in ports and 'R' in ports, f"boards not found ({ports}); set CUBE_COMMAND_PORT and CUBE_RENDER_PORT"
log = open(out_path, 'w', buffering=1)
start = time.monotonic()
lock = threading.Lock()
def note(tag, text):
    with lock:
        log.write(f"{time.monotonic() - start:.3f} {tag} {text}\n")
handles = {}
for tag, dev in ports.items():
    s = serial.Serial(); s.port = dev; s.baudrate = 115200; s.timeout = 0.1; s.dtr = False; s.rts = False; s.open()
    handles[tag] = s
seen_adc = threading.Event()
stop = threading.Event()
def reader(tag):
    buf = b''
    while not stop.is_set():
        buf += handles[tag].read(4096)
        while b'\n' in buf:
            line, buf = buf.split(b'\n', 1)
            text = line.decode('utf-8', 'replace').strip()
            if text:
                if tag == 'C' and text.startswith('ADC:'): seen_adc.set()
                note(tag, text)
threads = [threading.Thread(target=reader, args=(t,), daemon=True) for t in handles]
for t in threads: t.start()
def send(cmd):
    note('SEND', cmd)
    handles['C'].write((cmd + '\n').encode())
if not seen_adc.wait(4):
    send('mode adc')
    if not seen_adc.wait(6): note('MARK', 'no ADC lines'); 
vol = subprocess.run(['osascript', '-e', 'output volume of (get volume settings)'], capture_output=True, text=True).stdout.strip()
note('MARK', f'volume was {vol}')
subprocess.run(['osascript', '-e', 'set volume output volume 56'])
try:
    for song in songs:
        for cmd in [c.strip() for c in switches.split(';') if c.strip()]:
            send(cmd); time.sleep(0.2)
        time.sleep(gap)
        note('SONG', song)
        # CARD_EVERY=S: send "mode adc" every S seconds while a song plays.
        # In ADC mode that repeats the demand, i.e. "next card".
        every = float(os.environ.get('CARD_EVERY', '0'))
        player = subprocess.Popen(['afplay', '-t', str(seconds), song])
        nextCard = time.monotonic() + every
        while player.poll() is None:
            time.sleep(0.05)
            if every > 0 and time.monotonic() >= nextCard:
                send('mode adc'); nextCard += every
        note('END', song)
    time.sleep(gap)
finally:
    subprocess.run(['osascript', '-e', f'set volume output volume {vol or 50}'])
    note('MARK', 'done')
    stop.set(); time.sleep(0.3)

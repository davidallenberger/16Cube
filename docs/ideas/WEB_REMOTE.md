# Cubina web remote: design for approval (2026-12-17)

[Documentation index](../README.md) · [Hardware](../architecture/HARDWARE.md) · [Build](../DEVELOPMENT.md)

**Status (2026-12-17): approved and built. Verified by the owner on the
desktop cube (`esp32dev_remote`, Android phone): Next, Previous, Remix, Hold,
brightness and speed all work. BurnCube test still to do.**

Phones: the cube answers the Android, Apple and Windows "is there internet?"
checks, because Android otherwise drops Cubina within seconds of joining.
So no sign-in sheet appears: open `http://192.168.4.1` by hand (a bookmark helps). Both
remote builds log joins and page requests on USB serial (useful on the
desktop). Env
`burncube_remote` (and `esp32dev_remote` for the desktop). The plain
`burncube` and `esp32dev` builds are unchanged: same code, same sizes.

## Guest page and owner's page (owner, 2026-12-21)

| | Guest page | Owner's page |
| --- | --- | --- |
| Address | http://192.168.4.1 (any unknown address, and the older `/play`, lands here) | http://192.168.4.1/admin, then the PIN |
| For | One tablet, held sideways: Animations first, then the games | Review and tuning: everything described below |
| List | Every animation as a tile, by group; **Surprise me** | Every animation by number, in deck order; **Continue from** the last one reviewed on this tablet |
| Order | Next and Previous follow the deck; Auto-play follows the owner's setting | The same |
| Left out | Brightness, amps, memory, odds, code values, saved settings, speed buttons | - |
| Speed | Back to 100 % with each new animation | Stays where it is set |

Who is in charge (`ShowMode.h`, on the cube, so a sleeping tablet or lost
Wi-Fi changes nothing):

- **Random play** at power-on and whenever nobody is using a page: all enabled
  animations once in a shuffled order, then the words and icons in a shuffled
  order of their own (they want a different viewing distance), then again; normal card times,
  100 % speed.
- **Guest:** the first tap holds the cube on that animation. After one minute
  without a touch, random play returns and the page goes back to its menu.
  Looking through the list without choosing leaves random play running.
- **Owner:** opening `/admin` stops the deck where it is, with Auto-play off.
  **Back to guest mode** returns to random play; so do 30 minutes without a
  touch while Auto-play is off. With Auto-play on it keeps going in deck
  order (the whole deck takes longer than that on the BurnCube).

## How the cube plays by itself (owner, 2026-12-31)

The owner's page sets it in one group, for random play and for Auto-play on
either page. Kept until the cube is switched off (`ShowSettings`, `ShowMode.h`).

| Setting | Default | Choices |
| --- | --- | --- |
| Order | Random: every animation in a new order each round, as often as its `demoBoost` says (once or twice; Box 9 times, once per texture), then words and icons | In order: the list from where it is, all 9 Box textures and every shape motion |
| Each animation | 30 s on the BurnCube, 10 s on the desktop | 10 to 120 s, from the next animation on |
| Words and icons | 2 times around the cube | 1 to 4 |

Next and Previous always move one whole card.

Music animations have a group of their own (not on the BurnCube, which has no
music): random or in order (the Music app's list, each once), and 10 to 120 s
each; default random, 30 s. The command board's button keeps its own order.

**One set of controls at a time (owner, 2027-01-01).** The owner's page shows the
animation controls while an animation plays and the music controls (with **What
is plugged in?**) while a music animation plays. **All animations** and **All
music animations** open the other list and its controls. Speed does not change
music animations, so there it is only a line saying so.

**Test pattern, for photos:** the picture the cube starts with, held still or as
a repeating sequence (all 16 color sheets, then one at a time). It is in no
deck and not in the game menu. Next, or any animation, ends it; so does half an
hour without a touch.
On the BurnCube it is turned 180 degrees from the startup picture, so red faces
the owner's camera side; the startup test keeps the wiring order.

**Start** in either group begins with Auto-play on: the first one in order, or
a random one. For videos.

## Music app (owner, 2026-12-29)

A second app beside Animations: the 31 enabled audio routines, by group, each
with a drawing and a sentence. The same list and card page serve both apps
(`An` in `TouchPadPage.h`); the texts are in `AudioCardText.h`, the drawings in
`MusicArt.h`, served as `/music.json` and `/musicart.js`.

- The list and the page's Next and Previous follow the groups. The audio deck's
  own order (the command board's button) is unchanged.
- Picking one starts the audio app and reports `Music` on the return wire
  (`RenderReport.h`); the command board then listens to the sound input
  chosen on the owner's page. **Both boards need this version.**
- The card page shows what the cube hears: beats a minute, silence, or that the
  command board does not answer. No speed: the music decides.
- Where a routine picks among versions when it starts (Breathe's four shapes,
  Puddle Beat's directions, the equalizers' layouts, Waverly's paintbrush and
  colors...), each is a button. They are the `Choice` tables in
  `TestDemoAudio.cpp`: one string gives the roll's chances, the log's name and
  the buttons. Remix shows the next version, or new colors where they vary.
  Routines that are always the same have no Remix (owner, 2026-12-30).
- A minute with nobody at the page: while music plays, the audio animations go
  on by the owner's settings (a new one every 30 s); after a minute of quiet, random play returns
  (`MusicVisit` in `ShowMode.h`). Started with the command board's button, they
  stay as before.
- Leaving a game returns to whichever of the two was on before.
- A build without the command-board receiver (BurnCube) has no Music tile.

**What is plugged in? (owner, 2026-12-29).** The cube cannot tell, so the
owner's page has a button each for Bluetooth, Mac cable, DFPlayer and
microphone (`input:N`, `CubinaWire::InputId`). The command board switches,
remembers it, and reports what it uses with every packet: only that report
lights the button. A profile nobody has measured is named as such. Switching
does not end the animation or game on the cube. The Music card page names the
input for guests, who cannot change it.

## Wi-Fi password, PIN and saved messages (owner, 2026-12-23)

**Private file.** `render-board/cube_secrets.ini` holds the Wi-Fi password and
the owner's 6-digit PIN. Git ignores it. The remote envs do not build without
it. To make a new one:

```ini
owner_pin = <put pin here>
wifi_password = <put wifi PW here>
```

`tools/cube_secrets.py` turns it into a header in the ignored build folder. Do
not make these build flags: VS Code copies build flags into
`.vscode/c_cpp_properties.json`, which git tracks. The firmware files under
`render-board/.pio` contain both values, so do not share those either. Both
cubes use the same file.

**PIN.** The cube checks it, not the page. The right PIN gives that phone a
pass (a random cookie) for 12 hours, or until the cube is switched off or
**Lock this page** is tapped. The page, its live link and the saved messages
all need the pass. After five wrong tries everyone waits 1 minute, then 2, 4,
8 and 15 after each further one; phones that already have a pass keep it.

**Saved messages.** Off until switched on under **Messages people send** on the
owner's page; the switch is remembered through a power loss. Up to 3,000
messages, text and time only. Read shows the newest first; Download makes a
text file; Delete all empties the list at once and the storage at the next
power-up.

- While someone types live, the text is saved once: on Send, on Clear, when
  they leave, after 20 s without typing, or when most of it is deleted for
  something new. The last 20 s of typing is lost if the power goes.
- The cube has no clock. The time comes from the last page that connected.
- **Every upload deletes them** (`tools/blank_saved_messages.py`), and the cube
  deletes any it finds from a different build at power-up. Download first.
- They live in the data partition nothing else uses (`SavedMessages.h`). See
  the exception to the flash rule in section 3.


Names, groups and the one-sentence descriptions are in `CardText.h`: add a
line there for every new card, and a small drawing in `AnimationArt.h`
(`tests/card_index_test.py` checks both). Both cubes share one Wi-Fi name and
address but not one list (no Julia on the BurnCube), so a page left open checks
the list each time it reconnects and reloads if it changed. On the
pages a shader is a **Paintbrush** and has a friendlier name (`PageNames.h`);
the serial log and saved settings keep the code names:

| Code | Page |
| --- | --- |
| Solid | One Color |
| Uniform Cycle | Rainbow Cycle (Color Cycle with other palettes) |
| Spatial Gradient | Spread |
| Linear Flow | Flowing Spread |
| Noise Field | Clouds |
| Scatter | Digital Glitter |
| Distance Field | Lava Blobs |
| Hiphotic | Woven Rainbow |
| Distortion Waves | Ripples |
| Soap | Soap Swirl |
| Waving Cell | Waving Cell |

## Try it on the BurnCube

```sh
~/.platformio/penv/bin/pio run -d render-board -e burncube_remote -t upload
```

Join the Wi-Fi network **Cubina** and open http://192.168.4.1/admin.
It opens with **Auto-play Off**:
cards change only on Next or Previous. Tap Auto-play to turn it on: the next
card comes by itself after 30 s on the BurnCube (icons 20 s, messages two
passes, as in July; owner, 2026-12-21), 10 s on the desktop. (Owner,
2026-12-21: this button was called Hold; "Held" and "Waiting for Next" were
confusing. Hold on = Auto-play Off. The code and notes below still say hold.)

Checklist:
1. Boot wiring test and a Box card look right while the page is open
   (no shifted planes, no stray pixels). Then drag both sliders for a minute
   and watch again.
2. Next, Previous, Remix and Auto-play. Next and Previous move one whole card.
3. Brightness: 100 % shows 64/255; 0 % is dark.
4. Speed: 25 % and 400 % visibly slow down and speed up a moving card; "100%"
   returns to the tuned look. Buttons jump to 100, 125, 150, 200, 250, 300 and
   400 % (owner, 2026-12-21).
5. The heap line at the bottom stays steady over a few minutes.

Back to normal at any time:
`~/.platformio/penv/bin/pio run -d render-board -e burncube -t upload`

**Tuning speeds and brightness.** For a card that looks better faster,
slower or dimmer, set the sliders, then tap **Save brightness + speed**
(one button for both since 2026-12-18). Per-card brightness is not in the
firmware yet; the saved lines say what to add (dim only, never above the
ceiling). The list (kept on the phone)
records the card, its constant in TestDemo.cpp, today's value and the value
that matches the slider. Copy it and send it back; the numbers go into the
code as the new BurnCube speeds. The values shown are the BurnCube's
effective ones (`RATE_SCALE`/`MOVE_TIME_SCALE` already applied).

**Cards and versions (owner, 2026-12-18; replaces the per-step Next below).**
In the remote builds Next, Previous and auto-advance move whole cards. A
shape's motions and Box's nine textures are versions: Remix steps to the next
one, and each lap of the deck shows the next one too. Previous returns to the
version you saw (deck state and random seed are kept for 32 cards). The plain
builds still play every motion and texture as its own step.

The page gives full names ("Hemispheres · Tumbling") and lists a card's
versions with the one playing in bold, and the odds where it is a die roll.
Tapping a version replays the card with it and keeps the other listed choices;
colors and everything else are rolled again. The pick lasts for that showing
(Previous returns to it); Remix rolls normally. Fireworks and Flying Box change
during the card, so theirs are listed but not tappable. Choices that only change
direction, position or color are not listed.

**Shader and color arrows (owner, 2026-12-18).** ◀ ▶ beside Shader and Color
step through what the card itself may roll: its shaders, and its palettes minus
the per-shader block lists (dark ones only on Box). Solid colors step through
ROYGBIV; the normal random rolls still use every hue. The card restarts with
the same seed, so only the look changes. Two-color shapes step through the
named pairs. Wobbling Dish and What The Helix roll one look inside the effect;
`remotePlan` reports it and gives them arrows too. No arrows where objects pick
their own colors, or where the color is the design; Vertical Streamer lists its
four streams' looks. The "Save look: block" button was removed
2026-12-18 (owner: a distraction for now). Remix goes back to rolls. Plane Trails, Saddle and the radial Sine Wave
let you pick the axis; the rocking one, X or Y.

The page never says "Internal" (that stays in the serial log): a card shows its
live look, lists each object's look, or says "Fixed design" where the color is
the design. Effects need no extra code for this: `PaletteUtils::logTexture`,
which they already call for each choice, also reports to the page.

**Amps.** The estimate is for the cube the build is for, and the page names it:
BurnCube 24 V bulbs (60 mA each at full white), desktop 5 V seed pixels (15 mA
each at full white, owner 2026-12-18). Dark chips are assumed to draw 1 mA each
on both; that figure is not measured on the desktop.

Not done yet: BurnCube verification. Not in version 1: Remix on the audio
deck, and speed for cards that step once per frame without a clock.

## Design (approved 2026-12-17)

## What it is

The render board's own ESP32 radio starts a Wi-Fi access point named
**Cubina**. A phone joins it and opens one page (http://192.168.4.1; a
captive-portal answer makes most phones open it on their own). The page is
live over a WebSocket and has these controls:

| Control | Effect on the cube |
| --- | --- |
| **Next** / **Previous** | Jump one card step in the deck's visiting order. Each Box texture and each shape motion counts as its own step, as today. |
| **Remix** | Replay the current card step with new random choices (palette, shader, render, stretch, arms and so on). The card itself, its Box texture and its shape motion stay the same. |
| **Hold** | Same latch as the command board's Hold: the card keeps running and does not auto-advance. Next, Previous and Remix still work. |
| **Brightness** 0–100 % | 0 to `BRIGHTNESS` (64/255 on the BurnCube, 32 on the desktop). It can never go higher. Buttons jump to 50 % and 100 %. |
| **Speed** 25–400 % | One runtime factor on motion. 100 % is today's tuned speed, including the BurnCube's `RATE_SCALE`/`MOVE_TIME_SCALE` slow-down. |

The page shows, updated four times a second:

- Card name, step (for example `[34/71]`), shader, palette/color, and for
  shapes the render, motion and stretch: the same fields as the debug line
  `renderScene()` prints.
- Time left on the card, or "held".
- Brightness as `N/255`, and when the power cap is trimming a frame, the
  brightness actually applied.
- Estimated current for the shown frame, as lit amps plus about 4.1 A for dark
  chips, from the FastLED power model and the same 1440/210 conversion
  `POWER_CAP_AMPS` uses.
- Speed as a % and in the card's own unit, scaled. For example
  `50 ms/step × 1/2 → 25 ms/step` at 200 %, `0.30 RPS → 0.60 RPS`,
  `Spd 32 → 64`, or `Self-Timed`.
- Frames a second and the longest gap between two frames in the last second
  (2026-12-26), red under 20. A card can be slow in one build and fine in
  another (`tools/fastled_i2s_iram.py`), so check this before judging how a
  card looks, or one cube against the other.
- Free heap and its low-water mark, so memory can be watched without serial.
  Serial is unusable on the BurnCube after boot.

## Build flag and environments

- A new flag, `CUBINA_WEB_REMOTE`, defaults to 0. With 0, none of the new code
  is compiled and every current env builds exactly as today.
- A new env, **`burncube_remote`**, extends `burncube` and sets the flag
  to 1. The plain `burncube` env stays the known-good fallback: flash it to
  remove the remote entirely.
- Later, with the owner's OK, an `esp32dev-remote` env does the same for the
  desktop cube. The desktop has working USB serial, so it is also the easiest
  place to measure heap with the existing HEALTH log.
- **Partition table:** the current BurnCube image is 870 KB of a 1.31 MB app
  slot. Wi-Fi, lwIP and the web server add roughly 550–750 KB, which does not
  fit. The remote envs use `huge_app.csv`: a 3 MB app and no OTA. It fits the
  board's flash (16 MB on the Brainboard). `pio run -t upload` always writes
  the partition table too, so switching between `burncube` and
  `burncube-remote` needs no extra step.
- **New libraries**, pinned to exact versions like FastLED:
  `ESP32Async/AsyncTCP` and `ESP32Async/ESPAsyncWebServer`, which includes the
  WebSocket. The fallback is Arduino's built-in `WebServer` plus a small
  WebSocket library on its own core-0 task.

## 1. Speed as one runtime factor

Today `RATE_SCALE`/`MOVE_TIME_SCALE` are compile-time constants that set the
BurnCube base speed. Effects also keep their own time: about 400 `millis()`
calls in roughly 30 files, dozens of `delay(stepMs)`/`delay(15)` pacing calls,
and FastLED's `beat8`/`beatsin8`, which read `millis()` through `GET_MILLIS`.
Adding a speed argument to every effect would mean editing GeometryEngine and
Shapes draw functions, which is not allowed.

**Proposal: a scene clock, swapped in at compile time and only in the remote
build.**

- `SceneClock::millis()` returns virtual time:
  `v = vBase + (wall − wBase) × speed`. It uses a 64-bit microsecond count, so
  there is no drift at 100 %. When speed changes, `vBase`/`wBase` are re-anchored
  so motion never jumps. With speed never changed, `v == millis()` exactly, so
  100 % is bit-for-bit today's motion.
- `SceneClock::delay(ms)` waits `ms / speed` of wall time. Delay-paced
  effects, such as Planes, Boxes, Pipes, text scroll, Rubiks and Tetris,
  scale with it.
- In the remote env, a forced include (`build_src_flags = -include
  SceneClock.h`) redirects `millis()` and `delay()` in project sources to the
  scene clock. FastLED's `beat*` functions follow through
  `-DUSE_GET_MILLISECOND_TIMER`. **No effect source file changes.** Files that
  need real time opt out with an `#undef` at the top: CubeCore.cpp (frame
  pacing, which uses `micros()` anyway), CubeSystem.cpp, UARTReceiver.cpp, the
  web remote itself and the deck's card timer.
- **Card length stays in real seconds.** Every effect loop already calls
  `TestDemo::routineTimeRemaining(elapsed, duration)`. In the remote build,
  that check uses the deck's own wall-clock start for the active card instead
  of the effect's (now virtual) `elapsed`. A 15 s card is still 15 s at 25 %
  or 400 %, and "time left" is honest. Cards that end themselves (Rubiks,
  text that scrolls a fixed number of cycles, Tetris) take longer or shorter
  with speed.
- The speed is read once per frame at the frame checkpoint on the render
  task, so the clock is only ever touched from that one task.
- **Known limit:** an effect that adds a fixed step per frame and paces only
  on `showCube()`'s 60 Hz cap (no clock, no `delay`) will not change speed. If
  the owner finds such cards on the cube, the fallback for slowing them is a
  per-card extra frame wait in `showCube()`. That is not part of version 1.
- The page's native-unit readout comes from the same base values `speedBuf`
  prints today, kept as value plus unit (ms/step, RPS, phase, vel, Spd,
  Self-Timed) and scaled for display.

## 2. Heap and DRAM headroom

- Static DRAM today: 82 KB of 328 KB (BurnCube build). The render arena is a
  fixed 8 KB allocated at startup.
- Budget for the remote, typical ESP32 Arduino 2.0.x figures:
  - Wi-Fi SoftAP with static RX buffers: about 45–60 KB of heap.
  - About 5–10 KB for each connected phone.
  - AsyncTCP task stack: 8 KB.
  - Server, WebSocket and JSON buffer: about 10 KB.
  - Total: about 80–100 KB.
- Limits: at most two clients (owner plus a spare). JSON goes into a fixed
  512-byte buffer. The page is a gzipped `PROGMEM` blob, about 6 KB, so no
  file system is needed.
- Guard: if free heap is under 60 KB after Wi-Fi starts, the remote shuts
  itself down and the cube keeps playing.
- Verification: the page shows free, minimum and largest-block heap. The
  first measurement is on the desktop build over USB serial, if the owner
  agrees.

## 3. Wi-Fi interrupts and the FastLED I2S output

Read from the code:

- FastLED's I2S refill interrupt is allocated with flags `0`
  (`i2s_esp32dev.cpp:429`). That makes it a level-1 interrupt on the core that
  called `initCube()`, which is core 1, the Arduino loop. It is **not**
  `ESP_INTR_FLAG_IRAM`. The 2026-12-02 fix put its code in IRAM; it did not
  make it run while flash is busy.
- The Wi-Fi driver and lwIP run on core 0 (Arduino 2.x default). The new
  server task is pinned to core 0 too (`CONFIG_ASYNC_TCP_RUNNING_CORE=0`).
  Interrupts on core 0 do not mask core 1. No web code touches FastLED or
  the LED arrays.

The real risk is **flash writes**. Any flash erase or write, from either core,
disables the cache on both cores and holds every non-IRAM interrupt,
including the I2S refill. Four DMA buffers cover only about 120 µs. A held
refill stretches the LED stream: the same shifted-geometry symptom as the
December bug.

Rules that follow:

1. **No flash writes after the LEDs start.** `WiFi.persistent(false)`, no
   NVS, no SPIFFS or LittleFS, no OTA. Brightness and speed live in RAM and
   reset on reboot, to the ceiling and 100 %. That is today's behavior.
   **One exception (2026-12-23): saved messages.** `WebRemote::saveMessages()`
   writes at most one record (up to 252 bytes) per frame, on the render task,
   after the last frame has gone out and before the next one starts. Nothing
   is erased after the LEDs start. Reading is through mapped memory only:
   `esp_partition_read` stops the cache just like a write.
2. **Start Wi-Fi in `setup()` before `initCube()`.** PHY calibration may write
   NVS on first start; it does so before any LED frame is sent.
3. Keep the tested four DMA buffers. No other driver flags change.
4. Check on the cube:
   - With a phone connected and the page open (it streams status four times a
     second), watch the boot wiring test and a Box card for shifted planes or
     stray pixels.
   - Then drag both sliders continuously for a minute.
   - If anything glitches, flashing `burncube` removes the remote completely.

## 4. Where Next, Previous, Remix and Hold hook in

Everything runs on the render task at the existing checkpoint. The web task
only records requests.

- **Mailbox** (`WebRemote.cpp`): the web task bumps request counters for
  Next, Previous and Remix and stores Hold, brightness % and speed %, under a
  spinlock. `CubeSystem::frameCheckpoint()`, called by every `showCube()`,
  reads it once per frame. This is the same pattern as `RemoteInputs` for the
  UART.
- **Next:** `TestDemo::requestNext(Deck::Animation)`, then `changeState()`, then
  `throw AppExit::ModeChanged`. This is exactly what a second Animation button
  press does today. The throw unwinds the running effect within one frame. The
  ordered deck's own post-card `seqIndex` step is skipped by the unwind, and
  `advanceAnimation()` moves the cursor (Box textures and shape motions
  advance one step).
- **Previous:** a new card-step history in TestDemo.cpp. At each card start,
  `runEngine()` records `{seqIndex, orderedBoxStep, states[concept].motionMask}`
  in a 32-entry ring. Previous restores the entry before the current one and
  throws. This steps back exactly one card, Box texture or shape motion. Past
  the ring's start, it steps the cursor back one card.
- **Remix:** restores the *current* entry's snapshot and throws. `runEngine()`
  then replays the same step and re-rolls its random picks: palette, shader,
  render, stretch, Sine Wave rocking, Tartan or Passing Planes, Galaxy arms,
  Spray aim, Lava Lamp variant and so on. Some random choices are made inside
  effects. Those re-roll too, because the effect starts over.
- **Hold:** `frameCheckpoint()` sets `TestDemo::playbackHeld()` from the UART
  link every frame. On the BurnCube that is always false, because the receiver
  is compiled out. The change makes it `uartHold || webHold`. Release lets an
  expired card end at its next exit check, as today.
- **Brightness:** applied on the render task. The clamp is one function:
  `applied = min(BRIGHTNESS, (pct × BRIGHTNESS + 50) / 100)`, with `pct`
  clamped to 0–100 first. A `static_assert` and a host test in
  `tests/check.sh` cover it. `FastLED.setMaxPowerInMilliWatts` is not
  touched, so the 46 A cap still trims any frame on top of the slider. The
  ceiling and the cap are never raised.
- **Status:** `renderScene()` fills a small `CardStatus` struct at the same
  point it prints the debug line (name, step, shader, palette, render/motion,
  speed value plus unit). `showCube()` adds time left and the amps estimate
  every 250 ms. The estimate is `calculate_unscaled_power_mW` over the eight
  lines, about 4,096 pixel reads. The web task copies the struct under the
  spinlock and sends JSON.
- **Audio deck** (desktop, later): Next and Previous map to the existing
  `requestNext(Deck::Audio)` and `requestPrevious()`. Remix is not offered
  there in version 1.

## Owner answers (2026-12-17)

- Wi-Fi: **open network** for now (testing at home). WPA2 since 2026-12-23.
- Desktop heap measurement env: Claude's call. It will be added as a
  separate env; the desktop's own `esp32dev` env stays unchanged.
- Advance: today the BurnCube auto-advances every 15 s because it had no
  Next button. With the page, the remote build **starts with Hold on**
  (manual advance, use Next/Previous). Turning Hold off resumes auto-advance.

## Questions for the owner (original)

1. **Wi-Fi password.** Open, or WPA2? I recommend WPA2: anyone on the playa
   could otherwise change cards, though never past the brightness ceiling. The
   password would be a build flag in `platformio.ini`.
2. **Card length while speed is not 100 %.** Real seconds (recommended
   above), or stretch the card with speed?
3. **Env plan.** A separate `burncube-remote` env first, folded into
   `burncube` after you verify it on the cube (recommended)? Or put the flag
   straight into `burncube`?
4. **Card time.** The task brief says BurnCube cards run 35 s. The code on
   this branch says 15 s (`fb8552a`). The remote does not depend on it; which
   value do you want?
5. **Desktop.** May I add `esp32dev-remote` early, only to measure heap over
   USB serial before flashing the BurnCube? The desktop's own env stays
   unchanged.

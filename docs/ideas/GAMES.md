# Games brief (for the animation AI)

Rewritten 2026-11-28 by the audio and borrowing session. It is addressed to the
**AI that builds games** with the owner. Same process as
[ANIMATION_CHEAT_SHEET.md](../history/ideas/borrowing/ANIMATION_CHEAT_SHEET.md):
- go through each item with the owner, propose your build, and let the owner
  veto or change it;
- record decisions in the change log at the bottom;
- build, then tune on the cube.

The audio session **audits the result against the "Done when" lists**.

## 0. How games work in Cubina today [code]

- **Where they live:** games are apps in `render-board/src/Games/`, registered
  in `appRegistry[]` in `render-board/src/CubeSystem.cpp`. Each has a `run()`
  and a `renderIcon()`.
- **Input path:**
  - The touch pad page (below) is the only controller; Bluetooth gamepads were
    removed 2026-12-25.
  - The state is a `GamepadState` (`render-board/src/GamepadState.h`: d-pad, two
    axes, A/B/X/Y, shoulders, System/Select/Start).
  - Games read it with `RemoteInputs::gamepad()`, as Snake and Tetris do.
- **Exit:** the page's Exit button, or any mode button on the command board.
- **Registry order matters.** `AUDIO_APP` and `DEPTH_APP` are fixed indexes into
  `appRegistry[]`, and the game mode highlights a default entry. If you insert
  games, update those constants and check `tests/mode_button_test.cpp`.
  Inserting new games before "Diagnostics" keeps the menu grouped.
- **Current games:** Tetris 3D/2D, Breakout 3D/2D, Snake 3D/2D,
  Rubik's (scrambles itself, then the player solves it), Frogger,
  Pellet Chase 2D.

**Rules** (same as the animation sheet, section 2):
- don't touch audio files or `command-board/`;
- size everything from the canvas constants, so games run on 16³ and the
  10x10x16 cuboid;
- use fixed pools, with no heap growth while playing;
- run `tests/check.sh` before handing back.
- **Original look:** borrow mechanics, never another game's name, characters,
  colours, maze or sounds.

## Touch game pad (branch `touch-games`, 2026-12-18)

The owner wants everything driven from one tablet on a stand about 20 ft from
the cube: games first, then admin, drawing and a piano. First piece: a touch
game pad in the two remote builds (`esp32dev_remote`, `burncube_remote`).
**Status: the first version was flashed to the desktop cube and played; the
owner prefers it by far to a separate controller. The second round below
(2026-12-18) builds and passes its tests but is not yet flashed or played.**

- **Use:** join Wi-Fi **Cubina**, open http://192.168.4.1, tap a game.
  The control page at `/` is unchanged.
- **Path:** page -> WebSocket `/pad` -> `TouchPad.h` -> `RemoteInputs::gamepad()`.
  Most games need no changes. This also
  gives the BurnCube its first game input.
- **Menu:** picture tiles, one sheet in flash (`web/make_game_icons.py`).
- **Tetris:** slide to move, one step per 34 px. Swipe down drops the piece,
  once per touch; nothing else does. In 2D any swipe down of 70 px drops. In
  3D a slow slide down brings the piece toward you and a quick flick (60 px in
  0.2 s) drops it. Only the turn
  buttons remain, in one narrow column.
- **Controls:** horizontal only. Move area on the left, named buttons on the
  right. Snake starts on Swipe, Breakout uses a sliding stick, the rest start
  on Arrows; a button at the top switches Swipe and Arrows. Crossing hops up
  on a tap.
- **Rubik's:** the page draws the same puzzle in 3D. Flick a sticker and its
  layer turns that way (middle layers too); drag beside it to look around,
  in every direction including forward and backward (owner, 2026-12-23); the
  light cube turns to the side that faces you.
  The cube sends its stickers back, so the two cannot drift apart. The turning
  rule exists twice, in `RubiksTurn.h` and `TouchPadPage.h`: change both.
- **Memory:** the first version restarted the cube when a status message for
  the control page found no memory (crash record decoded). Now unsent messages
  are capped, status is skipped when memory is low, and the cube waits up to
  2 s for memory. While a page is open, serial prints `WebRemote: heap=...`
  every 5 s.
- **One player at a time:** another device sees "Someone else is playing".
- **Lost pad:** after 0.5 s of silence all buttons release and the game pauses
  with its last frame lit.
- **Back to the show:** games started from the page end after 1 minute
  without a touch (3 minutes for Rubik's, 15 Puzzle and 2048, and while the
  cube plays by itself in Watch; owner, 2026-12-21), or 1 minute without a page.
- **Delay:** the top right shows the Wi-Fi round trip, middle and worst of the
  last 40. It does not include the cube's own drawing time.

**Second round, to check on the desktop cube:**

| Check | Result |
|---|---|
| No restart through all games; lowest `min=` value on serial | |
| Snake 2D: left and right correct | |
| Breakout 2D and 3D: menus fill the cube; 4-wide and 4x4 paddles feel right | |
| Tetris 2D uses the whole face | |
| Rubik's: layer follows the flick; tablet view matches the side you face | |
| Frogger: speed and difficulty | |
| Pellet Chase 2D: speed and difficulty | |

**First test (desktop cube), Snake 2D:**

| Check | Result |
|---|---|
| Delay shown: middle / worst | |
| Swipe or Arrows: which feels better without looking | |
| Closing the page pauses; Resume continues | |
| Exit returns to the show | |
| Box card looks clean while the page is open | |

**Before an event:** the BurnCube's left and right checked from the stand's
side. (The Wi-Fi password and the PIN for admin are in since 2026-12-23:
[WEB_REMOTE.md](WEB_REMOTE.md).)

## Shape Fun (branch `touch-games`, 2026-12-20)

Replaces Draw 3D, which the owner found too painful to use ("throw out").

- The tablet shows our ten shapes (Shapes.h `ShapeType` order) as drawn
  buttons. Each tap sends `shape:<n>` on `/pad`; the cube queues up to 8.
- The cube places the shape at a random spot (most of it on the canvas), at
  40-85 % of the size that fills the canvas, at a random angle, solid or shell
  (crisp; no thin wires), in a full-value vibrant color or a full-value
  gradient palette. Each choice is printed on serial.
- Each shape fades out on a curve over 3 s; up to 12 at once, newest on top.
- A gamepad: any face button drops a random shape.
- Code: `Games/ShapeFun.cpp`. Draw 3D's files, the `/draw` page and its
  canvas messages are gone.

## 15 Puzzle and 2048 (branch `touch-games`, 2026-12-21)

- The 16 x 16 face is a 4 x 4 board of 4 x 4 light tiles, on the front and
  back faces like the other 2D games. Numbers do not fit in a tile, so the
  cube uses colors, and the tablet shows the same board with real numbers.
- 15 Puzzle, Numbers: a colored frame for the row (red, yellow, green, blue)
  around 1 to 4 white dots for the place in it. Pictures: one of eight message pictures cut into tiles,
  over a dim rainbow so that every tile differs and only the gap is dark.
- 2048: solid tiles, no dots; the plain colors have dark corners. 2 to 256 are red, orange,
  yellow, green, blue, indigo, violet, white; 512 is a red and blue checkerboard of 2 x 2 lights, 1024 is a rainbow across,
  2048 a rainbow up and down, 4096 a cycling color, and past that the cycling
  color has a white middle.
- The cube keeps the board and publishes it as text; the page draws only
  that, so the two always agree. Taps and swipes go up as `move:N`.
- Every puzzle can be solved: it is mixed from the solved board by real moves.
- Code: `Games/TileLogic.h` (rules, `tests/face_games_test.cpp`),
  `Games/Tiles2d.cpp` (drawing), `Tiles` in `TouchPadPage.h`.

## Game sounds (branch `game-sounds`, 2026-12-26)

A game says what happened: `GameSound::play(id)` once, `background(id)` over
and over (`GameSound.h`). For now the player's browser plays them, sent on the
pad's WebSocket within about 10 ms (`SoundQueue.h`, `Snd` in `TouchPadPage.h`).
Later the command board mixes them with the music for its own DAC; the games
stay as they are. Tetris music also
plays on the DFPlayer when one is connected; drop one of the two then.

- Opening tunes under 7 seconds play (owner): Pac-Man 4.2 s, Frogger 6.8 s,
  Breakout 2.8 s at each round. The background waits for the tune's end.
- Snake 3D and 2D (2026-12-29): our own sounds, a snake charmer's reed over a
  hand drum, a tick for each turn, a crunch that climbs a note per apple.
  `~/cubina-sounds/make_snake.py` makes them. Shape Fun has none yet.
- The Tetris song is cut to three of its six rounds (40 s) to save flash.
- The recordings are not in git (arcade games, a borrowed Rubik's clip).
  `tools/pack_game_sounds.py` packs them from `~/mame` and `~/cubina-sounds`
  into `render-board/web/game_sounds.bin`, which git ignores and the build puts
  in flash. Without it the build works and the games are silent: copy the file
  to any other checkout that flashes a cube.

## G0. Prove the existing games still work on the two-board setup

Before anything new, run each current game with the owner on the real
two-board cube and fill in this table. Fix what breaks, or list it for the
owner.

| Game | Launches from menu | Pad moves/rotates correctly | Buttons all work | Home exit works | Plays on cuboid build | Notes |
|---|---|---|---|---|---|---|
| Tetris 3D | | | | | | |
| Tetris 2D | | | | | | |
| Asteroids 3D | | | | | | |
| Breakout 3D | | | | | | |
| Breakout 2D | | | | | | |
| Snake 3D | | | | | | |
| Snake 2D | | | | | | |
| Rubik's | | n/a | n/a | | | |

Also check:
- what happens when the pad disconnects mid-game (it should pause, not crash);
- that input lag feels immediate. If it feels slow, measure the UART path
  before changing game code.

**Done when:** the table is filled in and committed as part of this file. Every
failure is either fixed or listed.

## G1. Crossing (road-crossing game, Frogger-style)

**Basic 2D version built 2026-12-18; named Frogger by the owner 2026-12-20**
(files still say Crossing; rules in
`Games/CrossingLogic.h`, tested by `tests/face_games_test.cpp`). The rest of
this section is the original brief.

- **Idea:** get a hopper from the floor to the top across lanes of moving
  traffic.
- **Build (3D):**
  - **Lanes are horizontal layers.** The player starts on the bottom layer and
    must reach the top.
  - Each lane layer has traffic: bars two or three voxels long, sliding along X
    or Y, wrapping around.
  - Alternate layers are "river" layers with drifting logs that carry the
    player. Falling in the water costs a life.
  - **Controls:** d-pad moves in X/Y within a layer. A hops up a layer, B hops
    down. The hop takes one tick.
  - **Reading it:** from any side face it reads like a classic lane view stacked
    vertically. The player is bright white and traffic uses palette colours.
  - **Difficulty:** lane speed rises each time the top is reached.
  - **2D option:** the same game on one face (16 x 16), for players who find 3D
    hard.
- **Size:** on 16³, use about seven lanes with a safe layer between groups. On
  the cuboid there are more layers (the tall axis), each 10 x 10.
- **Done when:**
  - it can be won and lost;
  - collisions are exact (no passing through a car);
  - logs carry the player;
  - it plays on both canvases;
  - an **autopilot demo** mode exists for attract mode (it may be simple).

## G2. Pellet chase (maze-chase adaptation, "dots without walls")

**Built as Pellet Chase 2D; a maze since 2026-12-20** (rules in
`Games/PelletLogic.h`, original code):

- **Maze:** blue blocks on a lattice with a corridor every third light, mirrored,
  with side tunnels on two rows and a house in the middle. Everyone keeps to
  the corridors. Fits 16 and 10 wide; 135 and 87 pellets.
- **Chasers:** the arcade game's published rules, distances scaled down. Red
  goes for you, pink for a spot 3 ahead, cyan mirrors red around you, orange
  turns away within 5. Corners and hunting alternate 7/20/7/20/5/20/5 s.
- **Scared:** 6 s at level 1, 1 s less each level, at least 2 s. Blue, then
  blinking blue and white for the last 2 s. Caught ones run home as a pale dot.
- **Big pellets** cycle through the rainbow.
- Colors follow the arcade picture at the owner's request, which overrides the
  "no original colors" rule below for this game.

The rest of this section is the original brief.

- **The owner's design:** no space wasted on walls. **Every voxel is a pellet**,
  and the only walls are the cube's sides. Chasers hunt you through open 3D
  space. Eat every pellet to win.
- **Source:** Cube Light already built exactly this design:
  `pat_pacman3d.cpp`, **MIT, code may be adapted**.
  [Link](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_pacman3d.cpp)
  - It has: pellets on every voxel, greedy chasers, and a breadth-first-search
    autopilot that heads to the nearest pellet while avoiding a halo around
    each chaser. The player bounces off the cube's walls.
  - **Change for Cubina:** Cube Light names its chasers after the original
    game's ghosts and uses their colours. **Remove those names and colours.**
    Give the chasers original colours from the palette and original names, or
    none.
- **Build:**
  - Pellets are dim (about 5-8% brightness), so the cube stays readable.
  - The eaten path shows as dark, so progress is visible.
  - The player is a bright point with a short trail.
  - Chasers are bright and coloured, with distinct simple rules: one chases
    directly, one aims ahead of the player, one wanders, one guards a region.
  - **Power pellets:** a few bright pellets. Eating one turns the chasers dim
    and fleeing for about 6 s, and you can catch them.
  - **Controls:** d-pad for X/Y, A/B for up/down.
  - **Autopilot:** keep Cube Light's solver, so the game can run as an ambient
    show. Any button press takes over.
- **Done when:**
  - every voxel starts as a pellet except the spawn points;
  - winning and losing both work;
  - no original-game names or colours remain;
  - autopilot can clear a level by itself;
  - MIT attribution sits at the top of the file;
  - it plays on both canvases;
  - the solver's memory is fixed (Cube Light uses static arrays the size of the
    canvas; keep that).

## G3. Slide (15-puzzle in 2D and/or 3D, with colours)

- **Idea:** the sliding-tile puzzle. One empty slot; slide a neighbouring tile
  into it. Tiles are coloured instead of numbered.
- **2D version (build first; it fits perfectly):**
  - 16 = 4 x 4, so one face holds a **4 x 4 grid of 4 x 4-voxel tiles**: the
    real 15-puzzle, 15 tiles plus a gap.
  - Extrude the tiles through the depth (or a few layers), so they read from
    the front and back.
  - **Colour = home position:** a smooth two-colour gradient across the grid.
    Solved, it looks like a smooth gradient; scrambled, it looks patchy.
  - **Controls:** the d-pad slides the tile next to the gap into it.
- **3D version (stretch):**
  - A 4 x 4 x 4 grid of solid 4-voxel blocks would **fill the cube and hide the
    inner blocks**. So draw each block smaller than its cell: a 2 x 2 x 2 core
    inside each 4 x 4 x 4 cell, which leaves see-through gaps.
  - Or use a 3 x 3 x 3 grid (26 blocks and a gap) with bigger gaps.
  - Colour: red by X, green by Y, blue by Z.
  - Controls: d-pad for X/Y, A/B for Z.
  - Offer 2 x 2 x 2 as an easy level.
- **Scramble rule:** scramble by **making random legal moves** from solved,
  never by shuffling. Some shuffles are unsolvable.
- **Autopilot:** scramble, then replay the move history backwards. That's
  simple and always works. A real solver is optional.
- **Cuboid:**
  - the 2D version on a 10-wide face uses a 3 x 3 grid (the 8-puzzle) of
    3-voxel tiles;
  - the 3D version uses 3 x 3 x 5.
- **Done when:**
  - 2D 4 x 4 is playable and detects a win;
  - the scramble is always solvable;
  - the slide is animated (about 150 ms), not a snap;
  - the 3D version, if built, shows inner blocks clearly;
  - the cuboid sizes work.

## Later (not in this round)

- **Snake autopilot with takeover:** Cube Light `pat_snake3d.cpp`, MIT.
- **Light-trail duel:** two players leave walls of light; the last one moving
  wins.
- **Snow globe:** tilt a gamepad and the flakes slide that way. This needs
  motion data, which `GamepadState` does not carry yet. That is a protocol
  change, owned by the audio and protocol session.
- **Phone game pad:** waits for WiFi.

## Order

G0 first, then G3 in 2D, G1, G2, and G3 in 3D if wanted.

## Change log

| Date | Item | Decision | Spec change |
|---|---|---|---|
| 2026-12-18 | Tablet station | Owner: one touch page on a stand drives everything; work on branch `touch-games`, `main` stays for BurnCube animations | New section "Touch game pad" |
| 2026-12-18 | Game pad layout | Owner: horizontal only | An upright screen asks to be turned |
| 2026-12-18 | Second round | Owner, after playing: Snake 2D left/right reversed; Breakout menus full size, paddles 4 wide and 4x4, Launch smaller; Tetris 2D full width; Rubik's by flicking layers on the tablet; basic Crossing 2D and Pellet Chase 2D | Built; see "Touch game pad" |
| 2026-12-18 | Asteroids | Owner: impossible to play, not interested now | Deferred |
| 2026-12-18 | Bluetooth | Owner leans heavily towards no Bluetooth on either board; web server and Wi-Fi could then move to the control board. A later option, on this branch only: the BurnCube is not set up for it | None yet |
| 2026-12-18 | Drawing app | Owner: 3D, with a finger, using the cube's shapes and fills; chose guide surfaces plus a depth strip after the review of standard methods | New section "Draw 3D"; first version has sheet, ball, box and plain colors |
| 2026-12-20 | Tetris 2D | Owner: touching the controller area dropped the piece, unusable | Slide control; Drop is its own button |
| 2026-12-20 | Asteroids 3D | Owner: remove, will not work on it | Off both menus; source kept |
| 2026-12-20 | Menu | Owner: use these pictures, text underneath | Picture tiles; Crossing and Draw pictures are our own |
| 2026-12-20 | Pellet Chase | Owner: blue maze everyone travels along, rainbow big dots, scared color cycle, real behavior per monster | See G2 |
| 2026-12-20 | Frogger | Owner: the game is "Frogger", with their frog picture | Crossing 2D renamed on the menus; file names unchanged. Overrides the "no original names" rule for this game |
| 2026-12-20 | Tetris 2D and 3D | Owner: swipe down in the game area drops; no Faster or Drop buttons; give their space to the game area | Built; Tetris 3D gained a hard drop (both triggers on a gamepad) |
| 2026-12-20 | Snake 3D | Owner: grid too fine; everything 2x2 | Snake, apple and picture now 2x2x2 blocks on a half-size grid |
| 2026-12-20 | Rubik's | Owner: cube should match the side the tablet shows | Turning the tablet view past about 50 degrees turns the whole puzzle a quarter on the cube (animated) and the view back a quarter |
| 2026-12-20 | Frogger | Owner: rainbow frog, a third of the speed, swipe to hop, everything 2x2, arcade hop, empty homes at the top | Rebuilt as 8 rows of 2x2 blocks: start, 3 road lanes, strip, 2 river lanes, homes (4 wide, 3 on the 10-wide face); frog shows half way for 90 ms on each hop; tap no longer hops |
| 2026-12-20 | Pellet Chase 2D | Owner: white dots, walls as bright blue as possible, player as bright as possible, player and chasers 25 % slower | Walls 0,0,255; dots white (110); player 255,255,0; player 220 ms a step, chasers 287 ms at level 1; scared chasers dark blue to stand apart from the walls |
| 2026-12-20 | Breakout | Owner: up/down should slide like left/right; paddle cannot move fast | Page already sends up/down the same as left/right; paddle research reported, not built yet |
| 2026-12-20 | Shape Fun | Owner: drawing too painful, throw it out; tap a shape icon, it lands at a random place, size and color and fades over 3 s | Built; Draw 3D removed; menu picture redrawn (`/icons3.jpg`) |
| 2026-12-20 | Breakout 2D and 3D | Owner: build the paddle research proposal | Tablet sends finger distance (`nudge:x:y`, hundredths of a light); 50 px = 1 light when slow, up to 3x above 0.4 px/ms; a flick glides to a stop in about 1/3 s; up/down same as left/right in 3D |
| 2026-12-20 | Tetris 2D and 3D | Owner: turn buttons 150 % of their size | Button column 0.25 → 0.375 of the row |
| 2026-12-20 | Breakout 2D and 3D | Owner: the tablet had no way to pick the mode that zooms through bricks | Page buttons Launch (Classic) and Zoom thru (X); on any pad X picks Zoom thru at the start; the mode is printed on serial |
| 2026-12-20 | Breakout 3D | Owner: an AI version that just plays | Third mode, Watch (Y on the page or pad): the paddle heads for where the ball will land, a little off center, and relaunches after 0.9 s |
| 2026-12-20 | Frogger | Owner: the frog can move a single row/column | Hops across move one light; up and down stay one 2-light row, since lanes are 2 high |
| 2026-12-20 | Touch menu | Owner: 2D games and Rubik's on top, 3D on the bottom | Six across: Tetris 2D, Breakout 2D, Snake 2D, Frogger, Pellet Chase 2D, Rubik's; then Tetris 3D, Breakout 3D, Snake 3D, Shape Fun. The cube's own menu order is unchanged |
| 2026-12-20 | Frogger | Owner: one light in all directions | Every hop is one light; the 2x2 frog can stand half in one lane and half in the next, and both halves must be safe; touching the homes row lands there; no mid-hop picture any more |
| 2026-12-20 | Pellet Chase 2D | Owner: scared chasers oscillate between dark blue and white | Blink every 300 ms while scared, every 100 ms in the last 2 s |
| 2026-12-20 | Frogger | Owner: up/down should be two (one row) after all; left/right one light | Back to the 544ec2a rules: one row up or down, one light across |
| 2026-12-20 | Pellet Chase 2x2 (new) | Owner: a version where the player and chasers are 2x2 | New game beside Pellet Chase 2D: one-light walls every third light make 2x2 cells (5 x 5; 3 x 5 on the 10-wide face), corridors two lights wide; everyone moves a cell at a time and slides a light at a time; same chaser rules, scare blink and colors; middle row wraps; uses Pellet Chase's menu picture |
| 2026-12-20 | Message (new) | Owner: a page to put someone's message on the cube for two loops so they can film it; our text features minus Hebrew and the Star of David; canned animations; WYSIWYG, hold a picture for rotate left / shimmer / rotate right | Message tile on the tablet: type text, tap pictures in (hold for the three choices; tap a picture in the message to change or remove it), text color or rainbow shimmer, Big or Full size, moving background and palette; live preview of the band around the cube; the cube counts 3-2-1 then scrolls it (two passes, or twice around the cube when short); background and text brightness fixed. The cube refuses anything but the page's 34 pictures, so no Hebrew, Star of David or hand-picked frames. 60 hat pictures (Clyde and 14 animations) and a new eggplant and peach added to the cube's art, now one shared copy (`IconArt.cpp`); counterclockwise turn (`L`) added to the scroller |
| 2026-12-20 | Pellet Chase Dark (replaces Pellet Chase 2x2) | Owner: 2x2 doesn't have enough going on; make another one-light version with dark space for contrast | Pellet Chase's rules on a 5-light lattice: blocks four lights thick drawn as outlines with dark middles, one-light characters, 103 pellets, mirrored, middle rows wrap. 16-wide face only (the 10-wide cube gets the usual maze). Bot clears 40/40 |
| 2026-12-20 | Message | Owner: a show in progress should be interruptible | While a message shows, the page offers Stop and "Show this now"; either ends it at once (countdown or scroll) |
| 2026-12-20 | Message | Owner: the CUBINA example's spinning picture didn't read as a cube; use Ms. Pac-Man | Example is now Ms. Pac-Man, CUBINA, Ms. Pac-Man |
| 2026-12-21 | Tetris 2D | Owner: 12 wide, two vertical dark blue lines as borders | Board is 12 lights wide in the middle of the face, a dark blue line on each side |
| 2026-12-21 | Tetris 3D | Owner: a Watch button | Watch, beside New game, has the cube play (the ambient Tetris player at its Fast speed); a slide or button starts your own game |
| 2026-12-21 | Breakout 3D | Owner: Watch 3x faster, in Zoom thru mode | Watch runs three steps a frame with the smash-through ball; relaunch wait cut from 900 to 300 ms |
| 2026-12-21 | Pacman (was Pellet Chase 2D and Pellet Chase Dark) | Owner: drop the original board, several dark boards in sequence for successive levels, label it Pacman | One game with four hollow-wall mazes, one per level, then around again; losing all lives goes back to the first. The bot clears 40, 40, 33 and 40 of 40 games on them |
| 2026-12-21 | Frogger | Owner: be a little tolerant; a car must be on the frog for a while | A car must stay on the frog 0.4 s (`GRACE_MS`). Water and hedges still count at once |
| 2026-12-21 | Message | Owner: open-mouth Ms. Pac-Man icon, no picture limit within the 40 characters, scroll past the keyboard, Clear button, no disco ball, new emoji | 40 letters and pictures in any mix (about two minutes on the cube at most); the page scrolls, with the message line always in sight; Clear; twelve emoji drawn for the cube ([picture](message-emoji.png)): fire, party popper, poop, party face, tears of joy, rolling laugh, smiling eyes, smiling with hearts, heart eyes, blowing a kiss, winking, star-struck |
| 2026-12-21 | Watch, Message | The cube left a game after 3 minutes without a touch | Watching and a message showing now count as playing |
| 2026-12-21 | Tetris 2D | Owner: the bars should be 2 wide | Dark blue bars two lights wide fill the space on each side of the 12-wide board |
| 2026-12-21 | Message | Owner: show the message once; Message tile back to its old picture; Pac-Man and Ms. Pac-Man with the small open mouth in the picture list; better crying-laughing face | The message comes in at one corner, goes around the cube once and leaves, so each side sees it whole one time (40 at Full: about a minute). Heart tile again. Tears of joy redrawn with a wide white grin and blue tears, and the rolling laugh to match |
| 2026-12-21 | Pacman | Owner: how long does Pacman take to cross the board; slow him a bit, perhaps the ghosts too | Both 25 % slower. Pacman 275 ms a light (was 220): 4.1 s across, was 3.3. Ghosts 359 ms at level 1 (was 287): 5.4 s across, was 4.3; 16 ms quicker each level, never below 291. The ghosts' timers (scared, corners, leaving home) stretch by the same 25 %, so it is the same game, slower. Steps now keep to the clock whatever the frame length |
| 2026-12-21 | Message | Owner: why are capitals the default? | The box asked the tablet for all capitals; now it types normally, with a capital only at the start of a sentence |
| 2026-12-21 | Message | Owner: keep the message rotating until someone exits or a minute passes with no touch; a speed slider; the lines around the poop's eyes are unnecessary | It goes around until Stop, Exit, a newer message, or a minute without a touch (a longer message always finishes its first time around), even if the tablet sleeps. The slider runs 50-200 % of the usual text speed and works on a message already going around. The dark swirl lines above and below the poop's eyes are gone |
| 2026-12-21 | 15 Puzzle (new) | Owner: a way to do the classic 15 puzzle without numbers on the cube; do both dots and pictures; the tablet should show the numbers | Built: tap a tile (or one further along) to slide it; row color and dots, or eight pictures; the tablet shows numbers either way |
| 2026-12-21 | 2048 (new) | Owner: the classic 2048 game if possible | Built: swipe on the tablet; color and dots on the cube, numbers, score and best score on the tablet |
| 2026-12-21 | 2048 | Owner: drop the dot rounds; ROYGBIV and white, one color for each power of two, then pink, rainbow across, rainbow up and down, color cycle | Done on the cube and the tablet. Blue leans to sky so it does not look like indigo |
| 2026-12-21 | 2048 | Owner: better than pink, a checkerboard with contrasting colors, red and blue like the opposing cones | 512 is four red and blue quarters, 2 x 2 lights each |
| 2026-12-21 | Message | Owner: why not show it in real time while typing? Speed up to 400 % | It is on the cube as it is typed: a new letter joins the text where it is, nothing jumps back, and changes of color, size or background show at once. Clear takes it down (no Stop button). Film it: 3-2-1 starts it over for a video. Speed runs 50-400 %, and drawing time now counts as part of each step, so the speeds are true |
| 2026-12-21 | Message | Owner: what makes the phone keyboard pop up? | Only a tap on the text line opens it; tapping pictures or examples used to move the cursor there, which could open it too. Done or Film it closes it |
| 2026-12-21 | 15 Puzzle | Owner: "dots" is not what people would call it; use an icon or a number | The button shows four small numbered tiles; the choice is called Numbers. The cube still draws row color and dots |
| 2026-12-21 | Message | Owner: 3-2-1 is not needed when the message shows by itself; make the button a reset | Start over sends the message back to its beginning at once; the countdown is gone |
| 2026-12-21 | Text Message (was Message) | Owner: call it Text Message; put it first in the menu; the keyboard should open only from an ABC icon in front of Pac-Man; default speed 100 % | First tile in the menu. ABC, before Pac-Man, opens and closes the keyboard; a tap on the text line only moves the cursor. Speed starts at 100 % each time the page is opened, instead of the last one used |
| 2026-12-21 | Text Message | Owner: the default background colors should be the first, the rainbow | It was, but the page brought back the last look used. Now every visit starts with white text, Full size, Flow in rainbow, 100 % speed |
| 2026-12-21 | Text Message | Owner: leave the last message, someone can clear it | The tablet keeps the last text and pictures until Clear, also after the page is loaded again, and shows them when Text Message opens. The look still starts at the usual one. Each device keeps its own |
| 2026-12-26 | Piano | Owner: a piano across the tablet; later the audio output board blends the sounds | New app, last in the menu. 2, 3 or 4 octaves, several fingers, note names. Each note sends a bar up all four sides, low notes left, one color per note name. The tablet makes a simple computed tone for now. Nothing taken from digitalpiano.app: its sound is the Salamander Grand Piano (Alexander Holm, CC BY 3.0); the FreePats Upright Piano KW is public domain (CC0) and small enough for a board |
| 2026-12-26 | Text Message | Owner: a space sometimes sends the cursor to the start | A space at the end did it: the browser adds a special space there, the page swapped it for a plain one, and that moved the cursor. The line now keeps plain spaces, and the cursor is put back after any such swap |
| 2026-12-26 | Text Message | Owner: background off by default for legibility; CUBINA with Ms. Pac-Man when nothing is written; white after the other colors; the same color choices for the text as for the background; the background should change with no text | Off is first and the default. With nothing written, Ms. Pac-Man, CUBINA, Ms. Pac-Man goes around until the first letter or picture (never saved). Text colors: the backgrounds' seven palettes at full value, flowing through the letters, Rainbow by default, then the plain colors with white last. A background shows without text. Hiphotic makes its own rainbow, so its palettes are greyed out |
| 2026-12-26 | Text Message | Owner: no other moving text styles after all, they are overkill and clutter; an empty cube looks dead | Text only flows. With nothing written and no background, a dim rainbow moves through the top and bottom layers until something is typed |
| 2026-12-26 | Piano, all sounds | Owner: the piano does not sound convincing; make it better, and plan to move all audio to the command board later | 15 recorded notes of a real Kawai upright (FreePats Upright piano KW, public domain CC0), 156 KB in the render board's flash, played by the tablet. **To do when the command board has its audio output board (PCM5102): move the piano and the game sounds there and mix them with the music.** The recordings then leave the render board's flash, which is nearly full |

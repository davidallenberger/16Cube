#include "CubeSystem.h"
#include "GameSound.h"
#include "AppMemory.h"
#include "SpacerCheck.h"
#include "TestDemo.h"
#include "Shapes.h"
#include "Audio.h"
#include "Depth.h"
#include "UARTReceiver.h"
#include "Games/Tetris.h"
#include "Games/Tetris2d.h"
#include "Games/Rubiks.h"
#include "Games/Breakout.h"
#include "Games/Breakout2d.h"
#include "Games/Snake.h"
#include "Games/Snake2d.h"
#include "Games/Crossing2d.h"
#include "Games/PelletChase2d.h"
#include "Games/ShapeFun.h"
#include "Games/Message.h"
#include "Games/Tiles2d.h"
#include "Games/Piano.h"
#if CUBINA_WEB_REMOTE
// Menu timers and remote status pacing use real time (SceneClock.h).
#undef millis
#undef micros
#undef delay
#include "WebRemote.h"
#include "RemoteLimits.h"
#include "TouchPad.h"
#include "ShowMode.h"
#endif

SystemState CubeSystem::currentState = SYS_STATE_RUN_APP;
int16_t CubeSystem::selectedMenuIndex = 0;
uint32_t CubeSystem::stateTimer = 0;

// Armed only while an app is running on the animation task.
bool teleportArmed = false;

namespace {
    bool menuNeedsRedraw = true;

    // These values remember the last command-board demand we have acted on.
    // They are owned by the animation task; the receiver does not write them.
    //
    // appliedControl: Have we accepted any remote demand since render boot?
    // appliedSession: Which boot of the command board issued that demand?
    //                 The command board chooses a new session ID on reboot.
    // appliedRevision: Which mode-button demand within that boot was applied?
    //                  A new button demand increments the revision, even if
    //                  it requests the same mode again.
    //
    // Repeated UART packets carry the same session/revision. Remembering this
    // pair stops each heartbeat or audio packet from restarting the app.
    bool appliedControl = false;
    uint32_t appliedSession = 0;
    uint32_t appliedRevision = 0;

    // The command board's last accepted mode. Leaving a game goes
    // back to this.
    CubinaWire::Mode demandedMode = CubinaWire::Mode::Animation;

#if CUBINA_WEB_REMOTE
    // The running game's pad watch (TouchPad.h). Render task only.
    PlaySession playSession;
    bool startedFromPage = false;  // the next launch came from /play
    // Where leaving a game goes, unless that is the game menu: the last
    // choice made on a page or on the command board.
    int16_t homeApp = 0;
    MusicVisit musicVisit;         // audio animations started from the page
#endif

    void renderAmbientIcon(TextureState &) {
        Shapes::animateStatic(SHAPE_MERKABA, 10, RENDER_SOLID, MODE_SPATIAL_GRADIENT);
    }

#if CUBINA_WEB_REMOTE
    // The startup pattern, held for photos. Only the owner's page starts it.
    bool patternSweep = false;
    void runPattern() {
        WebRemote::publishMusicCard(patternSweep ? "Test pattern, sequence" : "Test pattern", false);
        TestDemo::runTestPattern(patternSweep);
    }
#endif

    void runDiagnostics() {
        for (;;) {
            CubeSystem::handlePairingSandbox();
        }
    }
} // namespace

static void renderDiagIcon(TextureState &tex) {
    uint8_t pulse = beatsin8(50, 20, 255);
    CRGB col = CRGB(pulse, 0, 0);

    for (int z = 5; z <= 10; z++) {
        setVoxel(3, 3, z, col);
        setVoxel(4, 3, z, col);
        setVoxel(3, 4, z, col);
        setVoxel(4, 4, z, col);
    }

    for (int x = 1; x <= 6; x++) {
        if (x == 3 || x == 4) {
            continue;
        }

        setVoxel(x, 3, 7, col);
        setVoxel(x, 4, 7, col);
        setVoxel(x, 3, 8, col);
        setVoxel(x, 4, 8, col);
    }

    for (int y = 1; y <= 6; y++) {
        if (y == 3 || y == 4) {
            continue;
        }

        setVoxel(3, y, 7, col);
        setVoxel(4, y, 7, col);
        setVoxel(3, y, 8, col);
        setVoxel(4, y, 8, col);
    }
}

// Registry positions are also used by the mode-to-app mapping below.
// If entries are reordered, update AUDIO_APP, DEPTH_APP, and the game default.
static const CubeApp appRegistry[] = {
    {"Ambient Art", renderAmbientIcon, TestDemo::runAnimation},
    {"Tetris 3D", Tetris::renderIcon, Tetris::run},
    {"Tetris 2D", Tetris2d::renderIcon, Tetris2d::run},
    {"Breakout 3D", Breakout::renderIcon, Breakout::run},
    {"Breakout 2D", Breakout2d::renderIcon, Breakout2d::run},
    {"Snake 3D", Snake::renderIcon, Snake::run},
    {"Snake 2D", Snake2d::renderIcon, Snake2d::run},
    {"Rubiks", Rubiks::renderIcon, Rubiks::run},
    {"Frogger", Crossing2d::renderIcon, Crossing2d::run},
    {"Pacman", PelletChase2d::renderIcon, PelletChase2d::run},
    {"Shape Fun", ShapeFun::renderIcon, ShapeFun::run},
    {"Text Message", Message::renderIcon, Message::run},
    {"15 Puzzle", Fifteen2d::renderIcon, Fifteen2d::run},
    {"2048", Merge2d::renderIcon, Merge2d::run},
    {"Piano", Piano::renderIcon, Piano::run},
    {"Diagnostics", renderDiagIcon, runDiagnostics},
    {"Audio", Audio::renderIcon, TestDemo::runAudio},
    {"Depth Occupancy", Depth::renderIcon, Depth::run},
#if CUBINA_WEB_REMOTE
    {"Test Pattern", renderDiagIcon, runPattern},
#endif
};

static constexpr int AUDIO_APP = 16;
static constexpr int DEPTH_APP = 17;
#if CUBINA_WEB_REMOTE
static constexpr int PATTERN_APP = 18;
#endif
// Tetris 3D to Piano: what the touch page offers and what pauses.
static constexpr int FIRST_GAME = 1;
static constexpr int LAST_GAME = 14;
static constexpr int LAST_MENU = 15;  // Diagnostics
#if CUBINA_WEB_REMOTE
static constexpr uint8_t MUSIC_HEARD = 8;  // smoothed volume, of 255
#endif

void CubeSystem::setup() {
    // The render board consumes UART input; all input acquisition belongs to
    // the command board.
    RemoteInputs::begin();
    initAppMemory();
#if CUBINA_WEB_REMOTE
    const char *games[LAST_GAME - FIRST_GAME + 1];
    for (int i = FIRST_GAME; i <= LAST_GAME; ++i) games[i - FIRST_GAME] = appRegistry[i].name;
    WebRemote::setGames(FIRST_GAME, games, LAST_GAME - FIRST_GAME + 1);
#endif

    selectedMenuIndex = 0;
    changeState(SYS_STATE_RUN_APP);

    // Entry 0 starts normal Ambient Art, including without UART connected.
    // Run TestDemo::runHardwareWiringTest() explicitly when commissioning.
}

void CubeSystem::changeState(SystemState s) {
    // Cancel the old playback context before an app escape, preserving its
    // selected routine. A same-source audio advance does not change OS state.
    TestDemo::stopPlayback();
    if (s != SYS_STATE_RUN_APP || (selectedMenuIndex != 0 && selectedMenuIndex != AUDIO_APP)) {
        TestDemo::playbackHeld() = false;
    }
    currentState = s;
    stateTimer = millis();
    menuNeedsRedraw = true;
    clearAll();

    Serial.printf("Cube OS state=%u app=%d\n", unsigned(s), selectedMenuIndex);
}

#if CUBINA_WEB_REMOTE
bool CubeSystem::gameRunning() {
    return currentState == SYS_STATE_RUN_APP && teleportArmed &&
           selectedMenuIndex >= FIRST_GAME && selectedMenuIndex <= LAST_GAME;
}

// The touch page's part of the checkpoint: start or leave a game, hand this
// frame's touch pad to the games, and hold the cube still while the running
// game has lost its pad. Waiting here needs no change in
// any game: the last frame stays lit, and the wait is taken out of scene time.
void CubeSystem::touchCheckpoint(RemoteInputs::Control &c) {
    const auto go = [](int index, bool fromPage) {
        if (index) {
            selectedMenuIndex = int16_t(index);
            startedFromPage = fromPage;
            changeState(SYS_STATE_RUN_APP);
        } else if (demandedMode == CubinaWire::Mode::Game) {
            changeState(SYS_STATE_MENU);
        } else {
            // Back to what was on before; at first that is the ambient deck,
            // on the card it was on.
            selectedMenuIndex = homeApp;
            changeState(SYS_STATE_RUN_APP);
        }
        if (teleportArmed) {
            teleportArmed = false;
            throw AppExit::ModeChanged;
        }
    };

    uint32_t pausedAt = 0;
    bool paused = false;
    for (;;) {
        const WebRemote::Play play = WebRemote::takePlay();
        RemoteInputs::setTouchPad(play.pad);
        if (play.request > 0) {
            go(play.request, true);
        } else if (play.request == 0 &&
                   (currentState == SYS_STATE_MENU ||
                    (selectedMenuIndex >= FIRST_GAME && selectedMenuIndex <= LAST_GAME))) {
            go(0, false);
        }
        if (!gameRunning()) {
            WebRemote::publishPlay(0, false);
            break;
        }

        const GamepadState p1 = RemoteInputs::gamepad(ROLE_MASTER);
        const GamepadState p2 = RemoteInputs::gamepad(ROLE_PLAYER_2);
        const PlaySession::Step step =
            playSession.update(millis(), p1.connected || p2.connected, play.used || padInUse(p1) || padInUse(p2),
                               Message::showing(), play.watching);
        if (step == PlaySession::Step::Quit) {
            Serial.println("Game ended: nobody playing");
            WebRemote::gameLeft();
            go(0, false);
        }
        WebRemote::publishPlay(selectedMenuIndex, step == PlaySession::Step::Pause);
        if (step == PlaySession::Step::Run) break;

        if (!paused) {
            paused = true;
            pausedAt = millis();
            Serial.println("Game paused: no pad");
        }
        delay(10);
        // Keep the command board's mode buttons working while waiting.
        c = RemoteInputs::beginFrame();
        if (c.linked && (!appliedControl || c.session != appliedSession || c.revision != appliedRevision)) break;
    }
    if (paused) {
        SceneClock::excludePause(uint32_t(millis() - pausedAt));
        Serial.println("Game resumed");
    }
}
#endif

void CubeSystem::frameCheckpoint() {
    // This is the animation task's checkpoint, not the UART receive loop.
    //
    // UART task: validate packets and store their latest values under a mutex.
    // Animation task: copy those values here, choose the app, and escape from
    // the old app if needed. Only the animation task can exit its running app.
    //
    // beginFrame() returns control and freezes the matching audio input
    // under the same mutex, then releases it. No receiver mutex is held when
    // the app exits below, and a concurrent packet cannot mix two source demands.
    // Freeze the audio input before a possible app escape. The new
    // app must start with the new source's frame, not the preceding source.
    // This also advances the single musical clock once for the drawing pass.
#if CUBINA_WEB_REMOTE
    WebRemote::countFrame();
    WebRemote::saveMessages();  // the last frame is out, the next not begun
    RemoteInputs::Control c = RemoteInputs::beginFrame();
    touchCheckpoint(c);  // may wait here while a game is paused, or leave it
#else
    const RemoteInputs::Control c = RemoteInputs::beginFrame();
#endif

    // Hold is independent of mode revision: heartbeat repetition must never
    // advance/restart a routine or toggle the latch. Link loss releases it.
    // Restrict it to playlists so short menu-icon drawing calls still return.
#if CUBINA_WEB_REMOTE
    const bool playlist = currentState == SYS_STATE_RUN_APP &&
                          (selectedMenuIndex == 0 || selectedMenuIndex == AUDIO_APP);
    // Phone remote: requests recorded by the web task (core 0) are applied
    // here, on the render task, once per frame.
    const WebRemote::Controls web = WebRemote::takeControls(teleportArmed);
    const bool ambient = currentState == SYS_STATE_RUN_APP && selectedMenuIndex == 0;
    const bool pattern = currentState == SYS_STATE_RUN_APP && selectedMenuIndex == PATTERN_APP;
    // Speed scales the ambient deck only; games, menus and audio stay real time.
    // Leaving the deck for audio or a menu snaps the scene clock back to
    // wall time. A game runs at real speed but keeps its own offset, so time
    // spent paused does not count (touchCheckpoint).
    if (ambient) SceneClock::setSpeedPercent(RemoteLimits::clampSpeedPercent(web.speedPercent));
    else if (gameRunning()) SceneClock::setSpeedPercent(100);
    else SceneClock::syncToWall();
    applyRemoteBrightnessPercent(web.brightnessPercent);  // clamped to BRIGHTNESS
    // Audio routines keep waiting for Next while nobody uses a page.
    const bool hold = playlist && ((c.linked && c.playbackHeld) || web.hold || (web.show && !ambient && !musicVisit.active()));
    TestDemo::showSettings() = web.settings;
#else
    const bool hold = c.linked && c.playbackHeld && currentState == SYS_STATE_RUN_APP &&
                      (selectedMenuIndex == 0 || selectedMenuIndex == AUDIO_APP);
#endif
    if (TestDemo::playbackHeld() != hold) {
        TestDemo::playbackHeld() = hold;
        Serial.printf("Playback hold: %s\r\n", hold ? "ON" : "OFF");
    }

#if CUBINA_WEB_REMOTE
    static uint32_t lastPublish = 0;
    if (uint32_t(millis() - lastPublish) >= 250) {
        lastPublish = millis();
        uint8_t ceiling, set, applied;
        float lit, dark;
        estimateRemotePower(ceiling, set, applied, lit, dark);
        // Held: by the Hold button, or a card that stays until Next.
        WebRemote::publishFrame(ceiling, set, applied, lit, dark,
                                hold || pattern || TestDemo::Detail::animationDurationHeld(), ambient);
        WebRemote::publishPattern(pattern ? (patternSweep ? 2 : 1) : 0);
        const bool audio = playlist && !ambient;
        const RemoteInputs::AudioFrame sound = RemoteInputs::audio();
        WebRemote::publishMusic(audio ? TestDemo::audioCard() : 0,
                                !c.linked ? WebRemote::Heard::NoLink :
                                !CubinaWire::audioMode(c.mode) || !c.ready ? WebRemote::Heard::Starting :
                                sound.volumeSm < MUSIC_HEARD ? WebRemote::Heard::Quiet : WebRemote::Heard::Music,
                                sound.bpm);
        WebRemote::publishInput(uint8_t(c.input), uint8_t(c.askedInput), c.inputMeasured);
    }

    // Leave the running app for another within this frame.
    const auto switchTo = [](int16_t app) {
        selectedMenuIndex = app;
        homeApp = app == PATTERN_APP ? 0 : app;  // leaving a game goes to the animations
        changeState(SYS_STATE_RUN_APP);
        if (teleportArmed) {
            teleportArmed = false;
            throw AppExit::ModeChanged;
        }
    };
    // Audio animations nobody has left on for, with nothing to hear.
    if (playlist && !ambient &&
        musicVisit.update(millis(), RemoteInputs::audio().volumeSm >= MUSIC_HEARD, web.show)) {
        musicVisit.stop();
        TestDemo::remoteGoOn();
        switchTo(0);
        return;
    }
    if ((web.action == WebRemote::Action::Music || web.action == WebRemote::Action::MusicRandom) &&
        currentState == SYS_STATE_RUN_APP) {
        if (web.action == WebRemote::Action::Music) TestDemo::audioGoTo(web.card);
        else TestDemo::audioGoRandom();
        if (selectedMenuIndex == AUDIO_APP) return;  // the old one ends at its next loop
        musicVisit.start(millis());
        switchTo(AUDIO_APP);
        return;
    }
    if (web.action == WebRemote::Action::Pattern && currentState == SYS_STATE_RUN_APP) {
        patternSweep = web.pickIndex;
        musicVisit.stop();
        switchTo(PATTERN_APP);
        return;
    }
    // An animation picked from a page's list also ends a game or audio.
    // So does Surprise me; not the random play that starts when nobody is here.
    // The test pattern ends with any of them: Next, or nobody here for long.
    const bool jump = pattern || web.action == WebRemote::Action::Go ||
                      (web.action == WebRemote::Action::Random && !web.show);
    if (web.action != WebRemote::Action::None && currentState == SYS_STATE_RUN_APP) {
        if (selectedMenuIndex == 0 || jump) {
            selectedMenuIndex = homeApp = 0;
            musicVisit.stop();
            // Same escape as a command-board Animation press: move the deck
            // cursor, then unwind the running card within this frame.
            if (web.action == WebRemote::Action::Go) TestDemo::remoteGoTo(web.card);
            else if (web.action == WebRemote::Action::Random && web.show) TestDemo::remoteGoOn();
            else if (web.action == WebRemote::Action::Random) TestDemo::remoteGoRandom();
            else if (web.action == WebRemote::Action::Pick) TestDemo::remotePickVersion(web.pickLine, web.pickIndex);
            else if (web.action == WebRemote::Action::Look)
                TestDemo::remoteStepLook(web.pickLine == 1, web.pickIndex ? 1 : -1);
            else TestDemo::remoteStep(web.action == WebRemote::Action::Next ? TestDemo::RemoteStep::Next :
                                 web.action == WebRemote::Action::Previous ? TestDemo::RemoteStep::Previous :
                                 TestDemo::RemoteStep::Remix);
            changeState(SYS_STATE_RUN_APP);
            if (teleportArmed) {
                teleportArmed = false;
                throw AppExit::ModeChanged;
            }
            return;
        }
        if (selectedMenuIndex == AUDIO_APP) {
            if (web.action == WebRemote::Action::Previous) TestDemo::audioStep(-1);
            else if (web.action == WebRemote::Action::Next) TestDemo::audioStep(1);
            else if (web.action == WebRemote::Action::Remix) TestDemo::audioRemix();
            else if (web.action == WebRemote::Action::Pick) TestDemo::audioPick(web.pickLine, web.pickIndex);
        }
    }
#endif

    // A linked command is new to us if this is the first one, the command
    // board rebooted (session changed), or another mode demand was issued
    // (revision changed). Ordinary packets repeating the same pair do nothing.
    if (c.linked &&
        (!appliedControl || c.session != appliedSession || c.revision != appliedRevision)) {

        // Another demand for the same audio source means "next visual" only
        // when audio is already the active app. First contact, command-board
        // reboot, and switching audio sources select/restart the current
        // visual instead. Compare against the old demand before updating it.
        const bool advanceAudioRoutine =
            appliedControl && c.session == appliedSession && c.revision != appliedRevision &&
            c.mode == demandedMode && CubinaWire::audioMode(c.mode) &&
            currentState == SYS_STATE_RUN_APP && selectedMenuIndex == AUDIO_APP;

        const bool advanceAnimationRoutine =
            appliedControl && c.session == appliedSession && c.revision != appliedRevision &&
            c.mode == demandedMode && c.mode == CubinaWire::Mode::Animation &&
            currentState == SYS_STATE_RUN_APP && selectedMenuIndex == 0;

        // Mark the demand as handled before escaping the old app. Otherwise
        // the next checkpoint would see it as new and exit again forever.
        appliedControl = true;
        appliedSession = c.session;
        appliedRevision = c.revision;
        // The owner's page changed what the cube listens to: a game or an
        // animation is not interrupted, and a music animation hears the new one.
        const bool inputOnly = c.revision == c.inputRevision && CubinaWire::audioMode(demandedMode) &&
                               CubinaWire::audioMode(c.mode);
        if (inputOnly) {
            demandedMode = c.mode;
            return;
        }
#if CUBINA_WEB_REMOTE
        // The page started the audio animation and the command board now
        // listens for it: the one playing goes on.
        const bool answered = musicVisit.active() && !CubinaWire::audioMode(demandedMode) &&
                              CubinaWire::audioMode(c.mode) && currentState == SYS_STATE_RUN_APP &&
                              selectedMenuIndex == AUDIO_APP;
        demandedMode = c.mode;
        if (answered) return;
        homeApp = CubinaWire::audioMode(c.mode) ? AUDIO_APP : c.mode == CubinaWire::Mode::Depth ? DEPTH_APP : 0;
        if (!advanceAudioRoutine) musicVisit.stop();
#else
        demandedMode = c.mode;
#endif

        // Command-board mode buttons have authority over the current app.
        // All audio sources share the Audio app; acquisition chooses which
        // source supplies its data. Game mode opens the local game menu.
        if (CubinaWire::audioMode(c.mode)) {
            if (advanceAudioRoutine) {
                // TestDemo selects once and ends the old effect at its next
                // loop boundary. No OS restart is needed for an audio
                // routine change. The revision above is already acknowledged.
                if (c.stepBack) TestDemo::requestPrevious();
                else TestDemo::requestNext(TestDemo::Deck::Audio);
                return;
            }

            selectedMenuIndex = AUDIO_APP;
            changeState(SYS_STATE_RUN_APP);
        } else if (c.mode == CubinaWire::Mode::Depth) {
            selectedMenuIndex = DEPTH_APP;
            changeState(SYS_STATE_RUN_APP);
        } else if (c.mode == CubinaWire::Mode::Game) {
            selectedMenuIndex = 4; // Initially highlight Breakout 2D.
            changeState(SYS_STATE_MENU);
        } else {
            // First contact (boot, link regained, command-board reboot) that
            // demands the Ambient Art already running is not a new request:
            // keep the current scene instead of relaunching it.
            if (!advanceAnimationRoutine && currentState == SYS_STATE_RUN_APP &&
                selectedMenuIndex == 0) {
                return;
            }
            // Another Animation press skips the current scene immediately.
            // TestDemo owns any ordered-cursor adjustment before the escape.
            if (advanceAnimationRoutine) {
                TestDemo::requestNext(TestDemo::Deck::Animation);
            }
            selectedMenuIndex = 0;
            changeState(SYS_STATE_RUN_APP);
        }

        // Unwind the running app. The launcher preserves the new mode.
        if (teleportArmed) {
            teleportArmed = false;
            throw AppExit::ModeChanged;
        }
    }
}

void CubeSystem::loop() {
    // Catch remote demands between app calls as well. While an app is inside
    // its own loop, showCube() supplies the checkpoint for each shown frame.
    if (currentState == SYS_STATE_RUN_APP) {
        frameCheckpoint();
    }

    switch (currentState) {
    case SYS_STATE_BOOT_PAIRING:
        handlePairingSandbox();
        break;

    case SYS_STATE_MENU:
        handleMenu();
        break;

    case SYS_STATE_RUN_APP:
        handleApp();
        break;
    }
}

void CubeSystem::handleMenu() {
    GamepadState p1 = RemoteInputs::gamepad(ROLE_MASTER);
    GamepadState p2 = RemoteInputs::gamepad(ROLE_PLAYER_2);
    static uint32_t lastInput = 0;

    // The Game-mode menu offers games and diagnostics (FIRST_GAME to LAST_MENU).
    // It does not change the audio source or the command board's chosen mode.
    if (uint32_t(millis() - lastInput) > 200) {
        bool down = (p1.dpad & (CubinaInput::DpadDown | CubinaInput::DpadRight)) ||
                    p1.axisY > 200 || p1.axisX > 200 ||
                    (p2.dpad & (CubinaInput::DpadDown | CubinaInput::DpadRight)) ||
                    p2.axisY > 200 || p2.axisX > 200;

        bool up = (p1.dpad & (CubinaInput::DpadUp | CubinaInput::DpadLeft)) || p1.axisY < -200 ||
                  p1.axisX < -200 || (p2.dpad & (CubinaInput::DpadUp | CubinaInput::DpadLeft)) ||
                  p2.axisY < -200 || p2.axisX < -200;

        bool select = p1.a || p1.b || p1.x || p1.y || p2.a || p2.b || p2.x || p2.y;

        if (down || up) {
            selectedMenuIndex += down ? 1 : -1;

            if (selectedMenuIndex > LAST_MENU) {
                selectedMenuIndex = 1;
            }

            if (selectedMenuIndex < 1) {
                selectedMenuIndex = LAST_MENU;
            }

            lastInput = millis();
            menuNeedsRedraw = true;
        } else if (select) {
            lastInput = millis();
            changeState(SYS_STATE_RUN_APP);
            return;
        }
    }

    if (menuNeedsRedraw) {
        clearAll();
        static TextureState tex(MODE_UNIFORM_CYCLE, RainbowColors_p);
        appRegistry[selectedMenuIndex].renderIcon(tex);
        menuNeedsRedraw = false;
    }

    // Even an unchanged icon must service remote mode demands regularly.
    showCube();
}

void CubeSystem::handleApp() {
    clearAll();

    teleportArmed = true;
    try {
#if CUBINA_WEB_REMOTE
        const auto run = appRegistry[selectedMenuIndex].run;
        const bool puzzle = run == Rubiks::run || run == Fifteen2d::run || run == Merge2d::run;
        playSession.start(millis(), startedFromPage, puzzle ? PlaySession::THINK_MS : PlaySession::IDLE_MS);
        startedFromPage = false;
#endif
        Serial.printf("Launching %s\n", appRegistry[selectedMenuIndex].name);
        const auto app = appRegistry[selectedMenuIndex].run;
        const bool tetris = app == Tetris::run || app == Tetris2d::run;
        RemoteInputs::setActivity(tetris ? RenderReport::Activity::Tetris :
                                  selectedMenuIndex == AUDIO_APP ? RenderReport::Activity::Music
                                                                 : RenderReport::Activity::Other);
        const GameSound::Session sound(selectedMenuIndex >= FIRST_GAME && selectedMenuIndex <= LAST_GAME);
        app();
    } catch (AppExit) {
        RemoteInputs::setActivity(RenderReport::Activity::Other);
        // The app stack has unwound, including scene and game locals.
#if CUBINA_CHECK_SPACERS
        SpacerCheck::endScene(true);
#endif
        teleportArmed = false;
        return;
    }

    RemoteInputs::setActivity(RenderReport::Activity::Other);
    teleportArmed = false;
    changeState(SYS_STATE_MENU);
}

void CubeSystem::drawNumberOnFaces(uint8_t num, TextureState &tex) {
    uint8_t font[3][5] = {
        {0b111, 0b101, 0b101, 0b101, 0b111}, // 0
        {0b010, 0b110, 0b010, 0b010, 0b111}, // 1
        {0b111, 0b001, 0b111, 0b100, 0b111}  // 2
    };
    uint8_t zOffset = 5;

    for (int y = 0; y < 5; y++) {
        for (int x = 0; x < 3; x++) {
            if (font[num][4 - y] & (1 << (2 - x))) {
                CRGB color = tex.getColor(x, y, zOffset);

                // Center the three-pixel-wide digit; mirrored coordinates
                // make the digit readable on the opposing cube faces.
                int offset = (RNDR_X - 3) / 2;
                int fx = offset + (2 - x);
                int inv_fx = offset + x;

                setVoxel(fx, 0, y + zOffset, color);
                setVoxel(inv_fx, RNDR_Y - 1, y + zOffset, color);
                setVoxel(0, inv_fx, y + zOffset, color);
                setVoxel(RNDR_X - 1, fx, y + zOffset, color);
            }
        }
    }
}

void CubeSystem::handlePairingSandbox() {
    // The historical name is retained, but this now shows the
    // game pad: whether it is there and which buttons are down.
    const GamepadState p1 = RemoteInputs::gamepad(ROLE_MASTER);
    const GamepadState p2 = RemoteInputs::gamepad(ROLE_PLAYER_2);

    clearAll();
    static TextureState tex(MODE_UNIFORM_CYCLE, RainbowColors_p);
    drawNumberOnFaces(unsigned(p1.connected) + unsigned(p2.connected), tex);

    if (p1.connected) {
        if (p1.a) {
            setVoxel(0, 0, 0, CRGB::Blue);
        }

        if (p1.b) {
            setVoxel(1, 0, 0, CRGB::Red);
        }

        if (p1.x) {
            setVoxel(2, 0, 0, CRGB::Green);
        }

        if (p1.y) {
            setVoxel(3, 0, 0, CRGB::Yellow);
        }
    }

    showCube();
}

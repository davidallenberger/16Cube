#pragma once
// Game sounds. A game says what happened; who plays it is decided here. For now
// that is the browser of whoever is playing (WebRemote.cpp, TouchPadPage.h).
// Later it is the command board, which mixes the sounds with the music for its
// own DAC.
//
// The recordings are not in git (some come from arcade games):
// tools/pack_game_sounds.py packs them, in this order, and
// tools/game_sounds.py puts the pack in flash. Without a pack games are silent.
#include <stdint.h>

// Add a sound here and in tools/pack_game_sounds.py, then pack again.
#define CUBINA_GAME_SOUNDS(X) \
    X(PacOpening) X(PacWaka) X(PacSiren1) X(PacSiren2) X(PacSiren3) X(PacSiren4) X(PacSiren5) \
    X(PacPower) X(PacEyes) X(PacEatGhost) X(PacDeath) \
    X(FrogOpening) X(FrogMusic) X(FrogHop) X(FrogSquashed) X(FrogSplash) X(FrogNew) X(FrogGameOver) \
    X(BreakoutStart) X(BreakoutPaddle) X(BreakoutBrick) X(BreakoutLost) \
    X(TetrisMusic) X(TetrisLand) X(TetrisRows) X(TetrisOver) \
    X(FifteenSlide1) X(FifteenSlide2) X(FifteenSlide3) X(FifteenSlide4) X(FifteenSlide5) \
    X(FifteenShuffle) X(FifteenStuck) X(FifteenSolved) \
    X(MergeMove) X(Merge4) X(Merge8) X(Merge16) X(Merge32) X(Merge64) X(Merge128) X(Merge256) \
    X(Merge512) X(Merge1024) X(Merge2048) X(Merge4096) X(Merge8192) X(MergeOver) \
    X(RubiksTurn1) X(RubiksTurn2) X(RubiksTurn3) X(RubiksTurn4) X(RubiksTurn5) \
    X(RubiksTurn6) X(RubiksTurn7) X(RubiksTurn8) X(RubiksTurn9) X(RubiksTurn10) \
    X(SnakeStart) X(SnakeMusic) X(SnakeTurn) X(SnakeEat1) X(SnakeEat2) X(SnakeEat3) X(SnakeEat4) \
    X(SnakeEat5) X(SnakeEat6) X(SnakeEat7) X(SnakeEat8) X(SnakeDie)

namespace GameSound {
    enum Id : uint8_t {
        None,  // numbers start at 1
#define CUBINA_SOUND_ID(name) name,
        CUBINA_GAME_SOUNDS(CUBINA_SOUND_ID)
#undef CUBINA_SOUND_ID
        Count
    };

#if CUBINA_WEB_REMOTE
    void play(Id id);        // once, over whatever else is playing
    void background(Id id);  // over and over until the next one; None = quiet
    void game(bool on);      // a game starts or ends: silence. No sound outside games.
#else
    inline void play(Id) {}
    inline void background(Id) {}
    inline void game(bool) {}
#endif
    // One of several takes of the same sound.
    inline Id oneOf(Id first, int count, uint32_t random) { return Id(first + random % uint32_t(count)); }

    // Both Snakes: a higher note for each apple, the top one from the eighth on.
    inline void snakeAte(int apples) { play(Id(SnakeEat1 + (apples < 1 ? 0 : apples > 8 ? 7 : apples - 1))); }

    // Quiet again however the game ends, also by AppExit.
    struct Session {
        explicit Session(bool isGame) { game(isGame); }
        ~Session() { game(false); }
        Session(const Session &) = delete;
        Session &operator=(const Session &) = delete;
    };
}

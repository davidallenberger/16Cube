#pragma once
#include <Arduino.h>

// Decides what the DFPlayer plays: the songs, a game's music, or nothing.
// A game with music always plays it, even over a song; afterward the songs
// start again if they were on. Acquisition task only.
namespace MusicPlayer {
    void begin();
    void service(uint32_t now); // Every loop: sends the waiting commands.

    void startSongs();
    void stopSongs();
    void nextSong();
    void setVolume(uint8_t volume); // 0 to 30.
    bool songsOn();                 // Chosen as the audio source.

    void setGameMusic(bool on); // Tetris.
    bool gameMusic();
}

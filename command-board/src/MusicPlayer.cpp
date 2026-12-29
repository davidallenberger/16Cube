#include "MusicPlayer.h"
#include "BoardConfig.h"
#include "DfPlayer.h"

namespace {
    constexpr uint8_t VOLUME = 30; // Of 30. Strongest signal, no overload.
    DfPlayer player;
    bool songs = false;
    bool game = false;
}

void MusicPlayer::begin() {
    player.begin(Serial1, COMMAND_DFPLAYER_TX);
    player.stop(); // It keeps playing on its own if only this board restarted.
}
void MusicPlayer::service(uint32_t now) { player.service(now); }

void MusicPlayer::startSongs() {
    player.start(DfPlayer::Songs, VOLUME);
    songs = true;
    game = false; // A button took the music over.
}
void MusicPlayer::stopSongs() {
    player.stop();
    songs = false;
}
void MusicPlayer::nextSong() { player.next(); }
void MusicPlayer::setVolume(uint8_t volume) { player.setVolume(volume); }
bool MusicPlayer::songsOn() { return songs; }
bool MusicPlayer::gameMusic() { return game; }

void MusicPlayer::setGameMusic(bool on) {
    if (on) {
        player.start(DfPlayer::Tetris, VOLUME);
    } else if (game) {
        if (songs) {
            player.start(DfPlayer::Songs, VOLUME);
        } else {
            player.stop();
        }
    }
    game = on;
}

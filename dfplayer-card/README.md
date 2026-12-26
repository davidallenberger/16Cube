# DFPlayer card

`card/` is an exact picture of the DFPlayer's microSD card (FAT32).

| Folder | Holds | Plays |
|---|---|---|
| `01` | Songs: `001.mp3`, `002.mp3`, ... | DFPlayer button |
| `02` | Tetris music only: `001.mp3` | While Tetris runs |
| `mp3` | `0001.mp3` left/right test tone, `0002.mp3` a loud song | `tools/dfplayer_test` only |

The player loops one folder at a time, so the Tetris music never turns up among
the songs. The folder numbers are `DfPlayer::Folder` in
`command-board/src/DfPlayer.h`.

**Load a card:** put it in the Mac, then run `./load_card.sh "/Volumes/NO NAME"`.
It replaces folders `01`, `02` and `mp3`, reads every file back and compares it.

**Not in git:** songs and game recordings, because this project is public. Put
your own files in `card/01` and `card/02`. `tetris_folk_tune.mp3` is a free
stand-in for `card/02/001.mp3`: the folk song "Korobeiniki", arranged and played
by `make_theme.py`.

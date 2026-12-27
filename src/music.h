#ifndef MUSIC_H
#define MUSIC_H

#include <stdbool.h>
#include <stdint.h>

// The music, on the OPL2 FM synthesizer. It has all nine channels to itself.
typedef enum {
    SONG_TITLE,
    SONG_LEVEL_1, // and the other levels after it
    SONG_BOSS = SONG_LEVEL_1 + 7,
    SONG_LAST_BOSS,
    SONG_BONUS,
    SONG_GAME_OVER,
    SONG_VICTORY,
    SONGS,
    NO_SONG = 0xFF,
} song_t;

void music_init(void);
void music_play(uint8_t song); // from its start, unless it's playing already
void music_stop(void);
void music_pause(bool pause);

// Once a frame, with how many frames went by: the tempo holds even if the
// game has missed one.
void music_update(uint8_t frames);

#endif // MUSIC_H

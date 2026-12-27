#include <fcntl.h>
#include <unistd.h>
#include "music.h"
#include "xram.h"

// A song is a list of values for the OPL2's registers, frame by frame.
// tools/pack_opl.py makes it from a VGM file as the game is built, so that
// there's very little to do here:
//
//   4 bytes   where the song goes on after its end, from the file's start
//   then      1-127    this many pairs follow: a register and its value
//             128+n    wait for n frames
//             0        the end
#define SONG_END  0
#define SONG_WAIT 128

#ifndef SEEK_SET
#define SEEK_SET 0 // it's in stdio.h, which brings in a lot more
#endif

static const char *const files[SONGS] = {
    "ROM:Title.opl",
    "ROM:Level_01.opl", "ROM:Level_02.opl", "ROM:Level_03.opl", "ROM:Level_04.opl",
    "ROM:Level_05.opl", "ROM:Level_06.opl", "ROM:Level_07.opl",
    "ROM:Boss.opl", "ROM:BossFinal.opl",
    "ROM:Bonus.opl", "ROM:Gameover.opl", "ROM:Victory.opl",
};

static uint8_t playing = NO_SONG;
static int file = -1;
static uint32_t loop_start;
static uint8_t wait;
static bool music_paused;

// The song streams through a buffer in XRAM. It's a ring: the RIA fills one
// half from the ROM while the other half plays.
#define HALF (SONG_BUFFER / 2)
static uint16_t read_at, fill_at, filled;

static void fill(void)
{
    while (filled <= HALF) {
        // From the ROM to XRAM, without a byte going through the 6502.
        int got = read_xram(XRAM_SONG + fill_at, HALF, file);
        if (got <= 0)
            return;
        filled += got;
        fill_at = (fill_at + got) & (SONG_BUFFER - 1);
    }
}

static uint8_t next_byte(void)
{
    uint8_t value = xram0_peek8(XRAM_SONG + read_at);
    read_at = (read_at + 1) & (SONG_BUFFER - 1);
    filled--;
    return value;
}

static void start_at(uint32_t offset)
{
    lseek(file, offset, SEEK_SET);
    read_at = fill_at = filled = 0;
    fill();
}

// The OPL2 watches its 256 bytes of XRAM: writing one sets a register.
static void opl_write(uint8_t reg, uint8_t value)
{
    xram1_poke8(XRAM_OPL + reg, value);
}

// Let go of the key on every channel.
static void silence(void)
{
    for (uint8_t channel = 0; channel < 9; channel++)
        opl_write(0xB0 + channel, 0);
}

void music_init(void)
{
    xram0_set(XRAM_OPL, 0, sizeof(opl_t));
    xreg_ria_opl(XRAM_OPL);
}

void music_stop(void)
{
    if (file >= 0)
        close(file);
    file = -1;
    playing = NO_SONG;
    silence();
}

void music_play(uint8_t song)
{
    if (song == playing)
        return;
    music_stop();
    file = open(files[song], O_RDONLY);
    if (file < 0)
        return;
    playing = song;
    wait = 1;
    read(file, &loop_start, sizeof(loop_start));
    start_at(sizeof(loop_start));
}

void music_pause(bool pause)
{
    music_paused = pause;
    if (pause)
        silence();
}

static void play_frame(void)
{
    if (--wait)
        return;
    while (wait == 0) {
        uint8_t code = next_byte();
        if (code == SONG_END) {
            start_at(loop_start);
        } else if (code >= SONG_WAIT) {
            wait = code - SONG_WAIT;
        } else {
            while (code--) {
                uint8_t reg = next_byte();
                opl_write(reg, next_byte());
            }
            fill();
        }
    }
}

void music_update(uint8_t frames)
{
    if (file < 0 || music_paused)
        return;
    while (frames--)
        play_frame();
}

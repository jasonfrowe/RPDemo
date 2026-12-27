#include <fcntl.h>
#include <unistd.h>
#include "samples.h"
#include "xram.h"

// ROM:samples.bin, from tools/pack_samples.py, has the length of each sample
// (16 bits), and then all of them: 22050 bytes per second, 8 bits, unsigned.
#ifndef SEEK_SET
#define SEEK_SET 0
#endif

static int rom, pcm;
static uint16_t lengths[SAMPLES];

static uint8_t sample_priority; // the priority of what's playing, or 0
static uint16_t left;   // bytes of it that are still in the ROM
static uint16_t at, waiting; // and those in XRAM that the device hasn't taken

void samples_init(void)
{
    rom = open("ROM:samples.bin", O_RDONLY);
    read(rom, lengths, sizeof(lengths));
    pcm = open("PCM:22050,8,1", O_WRONLY);
}

void samples_play(uint8_t sample, uint8_t priority)
{
    if (priority < sample_priority || rom < 0 || pcm < 0)
        return;
    sample_priority = priority;
    left = lengths[sample];
    waiting = 0;

    uint32_t start = sizeof(lengths);
    for (uint8_t i = 0; i < sample; i++)
        start += lengths[i];
    lseek(rom, start, SEEK_SET);
    lseek(pcm, 0, SEEK_SET); // empties the device, so this one starts now
}

// A frame plays 368 bytes. The device takes up to 4096 in advance, so there's
// no hurry: this passes on as much as fits, and the rest next time.
void samples_update(void)
{
    if (!sample_priority)
        return;
    if (waiting == 0) {
        if (left == 0) {
            sample_priority = 0;
            return;
        }
        int got = read_xram(XRAM_SAMPLE, left < SAMPLE_BUFFER ? left : SAMPLE_BUFFER, rom);
        if (got <= 0) {
            sample_priority = 0;
            return;
        }
        left -= got;
        waiting = got;
        at = XRAM_SAMPLE;
    }
    int taken = write_xram(at, waiting, pcm);
    if (taken > 0) {
        at += taken;
        waiting -= taken;
    }
}

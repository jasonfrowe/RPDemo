#include "samples.h"
#include "sfx.h"
#include "sfx_table.h"
#include "xram.h"

// The PSG has eight channels. They are used in pairs, the lanes, so an effect
// can have two voices. Effects in different lanes never cut each other off:
// the player always hears their own shots, whatever the enemies fire.
//
// Each voice is a list of steps in XRAM. A step sets the channel, and then
// slides its pitch for some frames.
typedef struct
{
    uint8_t frames; // 0 is the end. With NEW_NOTE, the envelope restarts
    int16_t slide;  // added to the frequency each frame
    uint16_t freq;  // from here on it's a psg_channel_t, up to its gate
    uint8_t duty, attack, decay, release_wave, pan_gate;
} step_t;
#define NEW_NOTE 0x80
#define STEP_REGISTERS (sizeof(step_t) - offsetof(step_t, freq))
_Static_assert(sizeof(step_t) == 10, "Must match Voice.steps() in generate_sfx.py.");

typedef struct
{
    uint8_t frames; // left of this step, or 0 if it's silent
    uint16_t next;  // step, in XRAM
    uint16_t freq;
    int16_t slide;
} voice_t;

#define VOICES (LANES * 2)
static voice_t voices[VOICES];
static uint8_t lane_priority[LANES]; // of what's playing, or 0

// The most important effect that was asked for since the last update. The
// samples are the last lane.
#define NONE 0xFF
static uint8_t wanted[LANES + 1];

static uint16_t channel(uint8_t voice)
{
    return XRAM_PSG + voice * sizeof(psg_channel_t);
}

// Lets go of the note: it fades by its release.
static void gate_off(uint8_t voice)
{
    xram0_poke8(channel(voice) + offsetof(psg_channel_t, pan_gate), 0);
}

static void next_step(uint8_t i)
{
    voice_t *v = &voices[i];
    step_t step;

    xram0_read(&step, v->next, sizeof(step));
    v->next += sizeof(step);
    v->frames = step.frames & ~NEW_NOTE;
    v->freq = step.freq;
    v->slide = step.slide;
    if (v->frames == 0 || (step.frames & NEW_NOTE))
        gate_off(i);
    if (v->frames)
        xram0_write(channel(i), &step.freq, STEP_REGISTERS);
}

static void start(uint8_t effect)
{
    uint8_t lane = effects[effect].lane;
    if (effects[effect].priority < lane_priority[lane])
        return;
    lane_priority[lane] = effects[effect].priority;
    for (uint8_t i = 0; i < 2; i++) {
        uint8_t v = lane * 2 + i;
        uint16_t steps = effects[effect].voices[i];
        voices[v].frames = 0;
        if (steps == NO_VOICE) {
            gate_off(v);
        } else {
            voices[v].next = XRAM_SFX + steps;
            next_step(v);
        }
    }
}

void sfx_init(void)
{
    xram0_set(XRAM_PSG, 0, sizeof(psg_t));
    xreg_ria_psg(XRAM_PSG);
    for (uint8_t lane = 0; lane <= LANES; lane++)
        wanted[lane] = NONE;
    samples_init();
}

// This only makes a note of it. A mine fires 24 shots in one frame, and
// nobody can hear more than one of them.
void sfx_play(uint8_t effect)
{
    uint8_t *want = &wanted[effects[effect].lane];
    if (*want == NONE || effects[effect].priority > effects[*want].priority)
        *want = effect;
}

void sfx_update(void)
{
    for (uint8_t i = 0; i < VOICES; i++) {
        voice_t *v = &voices[i];
        if (v->frames == 0)
            continue;
        if (--v->frames == 0) {
            next_step(i);
        } else if (v->slide) {
            v->freq += v->slide;
            xram0_poke16(channel(i), v->freq);
        }
    }

    for (uint8_t lane = 0; lane < LANES; lane++) {
        if (voices[lane * 2].frames == 0 && voices[lane * 2 + 1].frames == 0)
            lane_priority[lane] = 0;
        if (wanted[lane] != NONE)
            start(wanted[lane]);
        wanted[lane] = NONE;
    }

    uint8_t sample = wanted[LANES];
    if (sample != NONE)
        samples_play(sample - SFX_FIRST_SAMPLE, effects[sample].priority);
    wanted[LANES] = NONE;
    samples_update();
}

#!/usr/bin/env python3
"""Generate Star Hopper's sound effects.

Most are for the PSG. Such an effect has one or two voices, and each is a list
of steps: so many frames (60 to a second) with the channel set one way, and its
pitch sliding. The explosions are samples instead, for the PCM device.

An effect belongs to a lane, a pair of PSG channels (the samples share one lane
of their own). Within a lane, a higher priority cuts off a lower or equal one.

This writes, for src/sfx.c and src/samples.c:
  src/sfx_ids.h          a name for each effect
  src/sfx_table.h        its lane, priority and voices
  music/sfx/psg.bin      the steps, which are loaded to XRAM
  music/sfx/<name>.wav   the samples. The build packs these (pack_samples.py).
                         One that exists already is kept, so it can be edited or
                         replaced by a recording; --samples makes it again.

Usage: python3 tools/generate_sfx.py [--samples]
"""

import math
import random
import struct
import sys
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RATE = 22050

SINE, SQUARE, SAW, TRIANGLE, NOISE = range(5)
NEW_NOTE = 0x80


class Voice:
    """One PSG channel. Levels go from 0 (loud) to 15 (silent), and the times of
    attack, decay and release from 0 (fast) to 15 (slow), as in the RIA
    datasheet's tables. A held note never gets louder than its attack level."""

    def __init__(self, wave, level, attack=0, decay=8, sustain=15, release=3, duty=255):
        self.end = struct.pack("<BBBBB", duty, level << 4 | attack, sustain << 4 | decay, wave << 4 | release, 1)
        self.out = b""

    def slide(self, start, stop, frames, new=False):
        """From one pitch to another, in Hz. The first step is always a new note."""
        slope = round((stop - start) * 3 / frames)
        flags = NEW_NOTE if new or not self.out else 0
        self.out += struct.pack("<BhH", frames | flags, slope, round(start * 3)) + self.end
        return self

    def notes(self, *pitches, frames):
        for pitch in pitches:
            self.slide(pitch, pitch, frames, new=True)
        return self

    def steps(self):
        return self.out + b"\0"


C5, E5, G5, C6, E6, G6 = 523.25, 659.25, 783.99, 1046.5, 1318.5, 1568.0


# ---- The PSG's effects ----

def player_fire():
    return Voice(SQUARE, 7, decay=5, duty=96).slide(1150, 380, 7),


def enemy_fire():
    return Voice(TRIANGLE, 6, decay=6).slide(520, 190, 8),


def player_hit():
    return (Voice(NOISE, 3, decay=7).slide(2400, 700, 12),
            Voice(SQUARE, 5, decay=7, duty=128).slide(240, 70, 12))


def boss_hit():
    return Voice(SQUARE, 6, decay=5, duty=64).slide(700, 1000, 6),


def asteroid():
    return Voice(NOISE, 4, decay=6).slide(1500, 350, 11),


def pickup():
    return Voice(SQUARE, 7, decay=6, duty=128).notes(G5, C6, E6, G6, frames=3),


def tally():
    return Voice(TRIANGLE, 5, decay=3).slide(C6, C6, 3),


def low_health():
    return Voice(SQUARE, 7, decay=5, duty=64).notes(660, 660, frames=8),


def level_clear():
    return (Voice(SQUARE, 6, decay=8, sustain=9, duty=128).notes(C5, E5, G5, C6, frames=9),
            Voice(TRIANGLE, 4, decay=6, sustain=9).notes(C5 / 2, E5 / 2, G5 / 2, C6 / 2, frames=9))


def extra_life():
    return (Voice(SQUARE, 7, decay=6, duty=128).notes(*[C6, E6, G6] * 4, frames=4),
            Voice(TRIANGLE, 5, decay=6).notes(*[C5, E5, G5] * 4, frames=4))


def victory():
    high = Voice(SQUARE, 6, decay=8, sustain=9, duty=128).notes(C5, E5, G5, C6, G5, C6, frames=8)
    low = Voice(TRIANGLE, 4, decay=6, sustain=8).notes(*[p / 2 for p in (C5, E5, G5, C6, G5, C6)], frames=8)
    return high.notes(*[E6, G6] * 6, frames=5), low.notes(*[C6 / 2, G5 / 2] * 6, frames=5)


# ---- The samples ----

def explosion(seconds, thump, bright, seed):
    """Noise that gets duller as it fades, over a thump that falls in pitch."""
    rng, out, low, lower, phase = random.Random(seed), [], 0.0, 0.0, 0.0
    n = int(seconds * RATE)
    for i in range(n):
        t = i / n
        cutoff = 1 - math.exp(-2 * math.pi * (bright * (1 - t) ** 3 + 90) / RATE)
        low += cutoff * (rng.uniform(-1, 1) - low)
        lower += cutoff * (low - lower)
        phase += 2 * math.pi * thump * (0.35 + 0.65 * math.exp(-6 * t)) / RATE
        attack = min(1, i / 60)
        out.append(attack * (1 - t) ** 2 * (3.2 * lower + 0.8 * math.sin(phase) * math.exp(-4 * t)))
    return out


def enemy_die():
    return explosion(0.35, 150, 5200, 1)


def player_die():
    return explosion(1.1, 95, 4200, 2)


def boss_die():
    """Seven explosions, one after another, and a last big one."""
    out = [0.0] * int(2.9 * RATE)
    parts = [(0.22 * i, explosion(0.6, 110 + 12 * (i % 3), 4600, 10 + i)) for i in range(7)]
    parts.append((1.5, explosion(1.4, 70, 3800, 20)))
    for start, part in parts:
        for i, v in enumerate(part):
            out[int(start * RATE) + i] += v * (1.0 if start < 1.5 else 1.4)
    return out


# ---- What goes where ----

# (effect, priority), by lane
PSG_LANES = {
    "PLAYER": [(player_fire, 1), (player_hit, 2)],
    "ENEMY": [(enemy_fire, 1), (asteroid, 2), (boss_hit, 3)],
    "PICKUP": [(tally, 1), (low_health, 1), (pickup, 2)],
    "JINGLE": [(level_clear, 1), (extra_life, 2), (victory, 3)],
}
# (effect, priority, peak)
SAMPLES = [(enemy_die, 1, 0.24), (player_die, 2, 0.45), (boss_die, 3, 0.5)]


def save_sample(path, x, peak):
    gain = peak * 32767 / max(abs(v) for v in x)
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", round(v * gain)) for v in x))


def main():
    steps, ids, rows = b"", [], []
    for lane, effects in PSG_LANES.items():
        for effect, priority in effects:
            voices = []
            for voice in effect():
                voices.append(str(len(steps)))
                steps += voice.steps()
            voices += ["NO_VOICE"] * (2 - len(voices))
            ids.append(effect.__name__.upper())
            rows.append(f"    {{LANE_{lane}, {priority}, {{{', '.join(voices)}}}}}, // {effect.__name__}")
    first_sample = len(ids)
    folder = ROOT / "music" / "sfx"
    folder.mkdir(parents=True, exist_ok=True)
    for effect, priority, peak in SAMPLES:
        path = folder / f"{effect.__name__}.wav"
        if "--samples" in sys.argv or not path.exists():
            save_sample(path, effect(), peak)
        ids.append(effect.__name__.upper())
        rows.append(f"    {{LANES, {priority}, {{NO_VOICE, NO_VOICE}}}}, // {effect.__name__}")
    (folder / "psg.bin").write_bytes(steps)

    note = "// Generated by tools/generate_sfx.py: change that, not this.\n\n"
    names = "\n".join(f"    SFX_{name}," for name in ids)
    lanes = "\n".join(f"    LANE_{lane}," for lane in PSG_LANES)
    (ROOT / "src" / "sfx_ids.h").write_text(
        f"#ifndef SFX_IDS_H\n#define SFX_IDS_H\n\n{note}enum {{\n{names}\n}};\n\n"
        f"#define SFX_FIRST_SAMPLE SFX_{ids[first_sample]} // these are in ROM:samples.bin\n"
        f"#define SAMPLES {len(SAMPLES)}\n\n#define SFX_DATA_SIZE {len(steps)}\n\n#endif // SFX_IDS_H\n")
    table = "\n".join(rows)
    (ROOT / "src" / "sfx_table.h").write_text(
        f"{note}#include <stdint.h>\n\nenum {{\n{lanes}\n    LANES, // and the samples'\n}};\n\n"
        f"#define NO_VOICE 0xFFFF\n\nstatic const struct\n{{\n    uint8_t lane, priority;\n"
        f"    uint16_t voices[2]; // offsets from XRAM_SFX\n}} effects[] = {{\n{table}\n}};\n")
    print(f"{first_sample} effects for the PSG, {len(steps)} bytes; {len(SAMPLES)} samples")


if __name__ == "__main__":
    main()

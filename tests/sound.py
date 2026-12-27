"""The three sound devices, all at the same time.

The emulator does the same every time, so what's left after subtracting a
recording without an effect is that effect alone.
"""

import array
import math
import re
import wave
from pathlib import Path

from game import Game

SRC = Path(__file__).resolve().parent.parent / "src"
NAMES = re.findall(r"^    (SFX_\w+),", (SRC / "sfx_ids.h").read_text(), re.M)
LANES = re.findall(r"^    (LANES|LANE_\w+),", (SRC / "sfx_table.h").read_text(), re.M)
LANE_OF = re.findall(r"^    \{(LANES|LANE_\w+), ", (SRC / "sfx_table.h").read_text(), re.M)


def record(effects=(), frames=90):
    with Game("--memseed", "1", "--seed", "1") as g:
        g.run(60)
        for effect in effects:
            i = NAMES.index(effect)
            g.cmd(f"poke wanted+{LANES.index(LANE_OF[i])} {i}")
        g.cmd(f'wav "sound.wav" {frames}')
    with wave.open("sound.wav") as w:
        return array.array("h", w.readframes(w.getnframes()))[::2]


def loudness(x):
    """Of the loudest 50 ms."""
    n = 2400
    return max(math.sqrt(sum(v * v for v in x[i:i + n]) / n) for i in range(0, len(x) - n, n))


music = record()
assert loudness(music) > 200, "no music"
for name in NAMES:
    alone = loudness([a - b for a, b in zip(record([name]), music)])
    print(f"{name:18} {alone:6.0f}")
    assert 400 < alone < 8000, name

everything = record(["SFX_VICTORY", "SFX_PLAYER_HIT", "SFX_BOSS_HIT", "SFX_PICKUP", "SFX_BOSS_DIE"])
assert max(map(abs, everything)) < 32767, "it clips"

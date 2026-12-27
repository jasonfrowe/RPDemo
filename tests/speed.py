"""60 pictures a second in the busiest parts of a level."""

import argparse

import rp6502
from game import BOSS, WAVES_DONE, Game

parser = argparse.ArgumentParser()
parser.add_argument("--level", type=int, required=True)
level = rp6502.parse_args(parser).level

with Game("--mute") as g:
    g.start(level)
    g.cmd("poke wave 4")
    before = g.peek("late_frames", 2)
    g.fly(1800)
    waves = g.peek("late_frames", 2) - before

    g.cmd(f"poke wave_state {WAVES_DONE}")
    g.cmd(f"wait game_state {BOSS} 5")
    before = g.peek("late_frames", 2)
    g.fly(1500)
    boss = g.peek("late_frames", 2) - before

print(f"level {level}: {waves} late frames in 30 s of waves, {boss} in 25 s of the boss")
assert waves <= 2 and boss <= 2

"""A boss comes, is beaten, and the bonus and the next level follow."""

import argparse

import rp6502
from game import BONUS, BOSS, ENDING, WAVES, WAVES_DONE, Game

parser = argparse.ArgumentParser()
parser.add_argument("--level", type=int, required=True)
level = rp6502.parse_args(parser).level

with Game("--mute") as g:
    g.start(level)
    g.run(20)
    g.cmd(f"poke wave_state {WAVES_DONE}")
    g.cmd(f"wait game_state {BOSS} 5")
    g.fly(200)
    g.cmd("poke boss_health 0")
    g.cmd(f"wait game_state {BONUS} 900")

    # Fire makes the counting go faster.
    g.cmd("press space")
    g.run(500)
    g.cmd("release space")
    g.run(80)
    assert g.peek("score", 4) >= 10000
    g.tap()
    if level < 7:
        g.cmd(f"wait game_state {WAVES} 200")
        assert g.peek("level") == level + 1
    else:
        g.cmd(f"wait game_state {ENDING} 5")

"""An enemy that flies into the ship hurts it, in a boss fight too."""

from game import BOSS, WAVES_DONE, Game

# The start of an enemy_t in src/enemy.c, up to its position: a diver that
# hovers right where the ship starts.
DIVER, DIVING = 4, 1
X, Y = 152 * 16, 149 * 16
ENEMY = [DIVER, 1, 0, 0, 0, DIVING, 0, 0, 0, 0, 0, 0, X & 255, X >> 8, Y & 255, Y >> 8, 0, 0, 0, 0]


def ram(g):
    assert g.peek("health") == 48
    g.cmd("poke enemies " + " ".join(map(str, ENEMY)))
    g.run(3)
    assert g.peek("health") == 44, "the enemy did no harm"
    assert g.peek("(enemies + 3)") >= 3, "the enemy didn't blow up"


with Game("--mute") as g:
    g.start()
    g.run(20)
    ram(g)

    g.cmd("poke health 48")
    g.run(120)  # until the ship can be hurt again
    g.cmd(f"poke wave_state {WAVES_DONE}")
    g.cmd(f"wait game_state {BOSS} 5")
    g.run(10)
    ram(g)

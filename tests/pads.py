"""A gamepad, and more buttons for it from GamepadMapper's file."""

import os

from game import Game

UP, RIGHT, FIRE, PAUSE = 0x01, 0x08, 0x10, 0x20
FILE = "JOYSTICK_SH.DAT"


def held(g, command):
    g.cmd(f"pad 0 press {command}")
    g.run(2)
    actions = g.peek("held")
    g.cmd(f"pad 0 release {command}")
    g.run(2)
    assert g.peek("held") == 0
    return actions & ~0x40


def buttons():
    with Game("--mute") as g:
        g.cmd("pad 0 connect")
        g.run(30)
        assert held(g, "up") == UP
        assert held(g, "right") == RIGHT
        for button in "abxy":
            assert held(g, button) == FIRE
        assert held(g, "start") == held(g, "select") == PAUSE
        g.cmd("pad 0 stick 127 0 0 0")
        g.run(2)
        assert g.peek("held") & 0x0F == RIGHT
        g.cmd("pad 0 stick 0 0 0 0")
        return held(g, "l1")


if os.path.exists(FILE):
    os.remove(FILE)
assert buttons() == 0
with open(FILE, "wb") as f:
    f.write(bytes([1, 4, 2, 0x40]))  # A is also bit 6 of btn0: L1
assert buttons() == FIRE
os.remove(FILE)

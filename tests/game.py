"""What the tests share: a Star Hopper to play."""

import rp6502

# game_state in src/game.c
TITLE, ARRIVING, WAVES, BOSS, LEAVING, BONUS, FAILED, ENDING = range(8)
WAVES_DONE = 3  # wave_state in src/waves.c


class Game(rp6502.Emu):
    def peek(self, name, size=1):
        data = self.cmd(f"dump {name} {size}").split()
        return int("".join(reversed(data)), 16)

    def run(self, frames):
        self.cmd(f"run {frames}")

    def tap(self, key="space"):
        self.cmd(f"press {key}")
        self.run(4)
        self.cmd(f"release {key}")
        self.run(4)

    def start(self, level=1):
        """From power-on into a level."""
        self.run(100)
        self.tap()
        self.cmd(f"wait game_state {WAVES} 60")
        for name in ("level", "wave_level"):
            self.cmd(f"poke {name} {level}")

    def fly(self, frames, invincible=True):
        """Dodge left and right, and fire."""
        self.cmd("press space")
        for i in range(frames // 20):
            key = "left" if i // 4 & 1 else "right"
            self.cmd(f"press {key}")
            self.run(16)
            self.cmd(f"release {key}")
            self.run(4)
            if invincible:
                self.cmd("poke health 48")
        self.cmd("release space")

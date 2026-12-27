"""The high score is still there after power-off."""

from game import ENDING, WAVES, Game

with Game("--mute") as g:
    g.start()
    assert g.peek("high_score", 4) == 0
    g.cmd("poke score $39 $30 0 0")  # 12345
    g.cmd("poke lives 0")
    g.fly(200)
    while g.peek("game_state") == WAVES:
        g.cmd("poke health 1")
        g.fly(20, invincible=False)
    assert g.peek("game_state") == ENDING
    high = g.peek("high_score", 4)
    assert high > 12345

with Game("--mute") as g:
    g.run(60)
    assert g.peek("high_score", 4) == high

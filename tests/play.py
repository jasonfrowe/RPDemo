"""A short game, from the title and back to it."""

from game import ENDING, TITLE, WAVES, Game

with Game("--mute") as g:
    g.run(100)
    assert g.peek("game_state") == TITLE
    g.start()

    # The enemies come, and shooting them scores.
    g.fly(900)
    score = g.peek("score", 4)
    assert score > 0

    # Nothing moves during a pause.
    g.tap("p")
    g.cmd("mark")
    g.run(30)
    g.cmd("expect-same")
    g.tap("p")
    g.run(10)
    g.cmd("expect-changed")

    # The last ship. What follows returns to the title by a button.
    assert g.peek("game_state") == WAVES
    g.cmd("poke lives 0")
    while g.peek("game_state") == WAVES:
        g.cmd("poke health 1")
        g.run(20)
    assert g.peek("game_state") == ENDING
    g.run(1100)
    g.tap()
    assert g.peek("game_state") == TITLE
    assert g.peek("high_score", 4) >= score

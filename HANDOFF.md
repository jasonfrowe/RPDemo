# Handoff: 2026-12-26

## State
- Playable from end to end, 7 levels. SDK 0.47. All 22 tests pass, with the llvm-mos that's installed here and with the newest.
- On the branch `overhaul`, not merged into `main`. **v3.0 is a draft release** on GitHub, for the user to review.
- Nobody has played it yet, neither here nor on hardware.
- README.md is the manual and a tutorial, CLAUDE.md says how to work on this.

## The overhaul
The user asked for the latest SDK, these two files, all of the code and README overhauled, and a sound engine that uses OPL2, PSG and PCM together.
- **Code**: all of it is new, in files by what they do. 44 KB rather than 51, and no late frames in the tests.
- **It plays as before.** Both versions ran in the emulator with the same keys, and their pictures were compared frame by frame: 34 scripted games, through
  all levels, bosses and endings. They part in some of them, and each one looked into came down to what's listed next, or to the old version reading a key one
  frame sooner when it was running late. The speeds and the rules are the same, but for
  contact in boss fights, which was changed after that comparison.
- **Different on purpose**: a new ship blinks for as long as nothing can hurt it (it stopped once it had risen); PAUSED no longer leaves bits of LEVEL 01 behind;
  explosions start one frame earlier; the ship stops flashing when the boss blows up; asteroids may appear elsewhere if the screen is full of shots.
- **Sound**: the music is the same, note for note. The effects are all new, so they no longer sound like the old ones: shots, hits, pickups and jingles on the PSG,
  and three explosions as samples. Asteroids and hits on a boss have sounds of their own.
  The old effects' files are deleted; they're in git, up to 3ab867f.
- **The high score** is now on the `SAVE:` drive, so it's kept in the browser too. Scores in the old `highscore_starhopper.dat` are not taken over.
- **README** is a new tutorial in 17 steps. It starts from a program of its own, `tutorial/first_sprite.c`.

## To release v3.0
1. Play it (below). The ROMs attached to the draft are from commit 8461b02: after any change to the game, build them again and replace both.
2. Merge `overhaul` into `main`, which publishes the web player.
3. Publish the draft. It makes the tag `v3.0` at the tip of `overhaul`: set the target to `main` if that branch is gone by then.

## The user has decided
- GamepadMapper stays.
- Enemies hurt by contact in boss fights, too. In the first version they didn't, which was a bug.

## To check by playing
- **Boss fights are harder now**, as the enemies around the boss hurt. Is it still fair, above all on level 4, where one has to stay alive?
- **The effects**: are they nice, and loud enough against the music? Levels and pitches are in `tools/generate_sfx.py`, and the last number of each of `SAMPLES` is the
  explosions' volume. They were only measured, not listened to.
- **On hardware**: all of it, above all the sound, saving to the USB drive, and a gamepad.

## Open questions
- **The compiler here is older than the one CI uses.** This updates it, for all of the projects:
  `curl -fsSL https://raw.githubusercontent.com/picocomputer/.github/main/install/llvm-mos.sh | sh`
- The OPL2 has two channels free for richer music, as in RP6502_Driver.

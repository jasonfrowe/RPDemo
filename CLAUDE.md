# Star Hopper: a shoot-em-up for the Picocomputer 6502, and its tutorial (llvm-mos, C)

**This project shows people how to program the Picocomputer.** The code is there to be read: follow the Picocomputer's documentation, prefer the
plain way to the clever one, and keep README.md, which is a tutorial, in step. HANDOFF.md has the current state: keep it up to date.

## Build / test
- `cmake --preset llvm-mos/Release`, `cmake --build --preset llvm-mos/Release -j8` → `build/llvm-mos/release/RPStarHopper/`.
- `ctest --test-dir build/llvm-mos/release -j8`: about 15 seconds. All must pass before a commit.
- The tests poke statics by name (`game_state`, `level`, `wave_level`, `wave_state`, `wave`, `health`, `boss_health`, `lives`, `score`, `wanted`, `held`).
  **A name that two files use can't be looked up**, so those must stay unique. `tests/game.py` has copies of a few enum values.
- README.md quotes the source, with the file's name in a comment above each quote. The `readme` test says which quote no longer matches.
- The `<!-- rp6502 ... -->` comment above README's screenshot is read by the SDK's web workflow: leave it there.
- CI builds with the newest llvm-mos, which may be newer than the one here. A push to `main` publishes the web player. Commit and push only when the user says so.
- `tools/rp6502.*` and `cc65-*` come from the SDK: update them, don't edit them.

## Style
- `//` comments that say why. 4 spaces. A module's functions start with its name; statics don't. Tables rather than chains of `if`.
- One variable for what something is doing (an enum), not several flags.
- `src/datasheet.h` is copied from the datasheets' `xram.h` blocks, unchanged. The game's own map is `src/xram.h`, and its sizes are in `src/layout.h`.

## The picture
- `main.c`: wait for vsync, commit, then update. **Only `sprites.c`, `starfield.c` and `hud.c` write to the screen's XRAM, and only in `_commit()`**, or it tears.
- Planes: 0 far stars and shots, 1 near stars and enemies, 2 HUD and player. 0 and 1 start at line 24.
- A boss is enemy slots 26-31. `enemies_clear()` hides those too, so `stop_fighting()` shows the boss again.
- Effects of color (engine, flashes, weak spot, health, rainbow) change one palette entry, in a RAM copy of the palette.
- `hud_` setters may be called every frame: they draw only when the value has changed. `hud_title()` makes them all draw again.

## The game
- `game.c` has the states and all rules about what follows what. `fix_t` is in sixteenths of a pixel.
- Random numbers start from fixed seeds, so the same keys give the same game. **The order of the draws matters** for that: a new draw changes every wave after it.
- Shots, enemies and the boss itself all hurt by contact (`check_hits()`), in a boss fight too. Test: `contact`, which writes an `enemy_t` byte by byte.
- `player_calm()` ends the flash and the moment of safety after a hit.

## Sound: three devices at once
- OPL2, music only (`music.c`). `tools/pack_opl.py` packs `music/*.vgm` at build time; the format is described in `music.c`. Channels 7 and 8 are free.
- PSG, effects (`sfx.c`): four lanes of two channels. `sfx_play()` only notes the request, and `sfx_update()` plays the most important per lane.
- PCM, explosions (`samples.c`): one at a time. The order in `CMakeLists.txt` must be that of `SAMPLES` in `tools/generate_sfx.py`.
- `python3 tools/generate_sfx.py` writes `sfx_ids.h`, `sfx_table.h`, `psg.bin` and any WAV that's missing. It keeps the WAVs that are there, as they may
  have been edited; `--samples` makes them all again.
- A held PSG note only sounds at levels no louder than its attack level.
- To hear or measure: `wav "f.wav" FRAMES` in a script, without `--mute`. The emulator is exact, so subtracting a recording without the effect leaves the effect.
- `SEEK_SET` and some `RIA_ATTR_` names are missing from older compilers' headers.

## Room
- RAM: about 16 KB free. XRAM: about 22 KB. `-Os` it is: `-O2` doesn't fit, and `-Oz` was late in level 5. The `speed_` tests check.

cmake_minimum_required(VERSION 3.28)

include(${CMAKE_CURRENT_LIST_DIR}/tools/rp6502.cmake)

project(RPStarHopper C CXX ASM)

# The tools that pack the music and the samples need only Python itself.
find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_executable(RPStarHopper)

# The names in src/xram.h must be even addresses.
rp6502_align(RPStarHopper "XRAM_.*")

# Art, loaded into XRAM with the ROM. src/xram.h says where.
rp6502_asset(RPStarHopper XRAM(XRAM_PLAYER_IMAGES) images/Player_4bpp.bin)
rp6502_asset(RPStarHopper XRAM(XRAM_PLAYER_PALETTE) images/Player_4bpp_palette.bin)
rp6502_asset(RPStarHopper XRAM(XRAM_PROJECTILE_IMAGES) images/Projectiles_4bpp.bin)
rp6502_asset(RPStarHopper XRAM(XRAM_PROJECTILE_PALETTE) images/Projectiles_4bpp_palette.bin)
rp6502_asset(RPStarHopper XRAM(XRAM_ENEMY_IMAGES) images/Enemies_4bpp.bin)
rp6502_asset(RPStarHopper XRAM(XRAM_ENEMY_PALETTE) images/Enemies_4bpp_palette.bin)
rp6502_asset(RPStarHopper XRAM(XRAM_TILES) images/StarFields_tiles_4bpp.bin)
rp6502_asset(RPStarHopper XRAM(XRAM_STARS_PALETTE) images/StarFields_tiles_4bpp_palette.bin)
rp6502_asset(RPStarHopper XRAM(XRAM_HUD_PALETTE) images/StarFields_tiles_4bpp_palette.bin)
rp6502_asset(RPStarHopper XRAM(XRAM_STARS_FAR_MAP) images/StarFields_BG_map.bin)
rp6502_asset(RPStarHopper XRAM(XRAM_STARS_NEAR_MAP) images/StarFields_FG_map.bin)
rp6502_asset(RPStarHopper XRAM(XRAM_HUD_TITLE_MAP) images/StarFields_HUD_map.bin)

# Sound effects for the PSG, also in XRAM.
rp6502_asset(RPStarHopper XRAM(XRAM_SFX) music/sfx/psg.bin)

# Music for the OPL2. It stays in the ROM, as files that the game opens.
foreach(song Title Level_01 Level_02 Level_03 Level_04 Level_05 Level_06 Level_07
        Boss BossFinal Bonus Gameover Victory)
    set(vgm ${CMAKE_CURRENT_SOURCE_DIR}/music/${song}.vgm)
    set(opl ${CMAKE_CURRENT_BINARY_DIR}/${song}.opl)
    set(pack ${CMAKE_CURRENT_SOURCE_DIR}/tools/pack_opl.py)
    add_custom_command(
        OUTPUT ${opl}
        COMMAND ${Python3_EXECUTABLE} ${pack} ${vgm} ${opl}
        DEPENDS ${pack} ${vgm}
        VERBATIM
    )
    rp6502_asset(RPStarHopper ${song}.opl ${opl})
endforeach()

# Samples for the PCM device, all in one file. In the order of src/sfx_ids.h.
set(samples enemy_die player_die boss_die)
list(TRANSFORM samples PREPEND ${CMAKE_CURRENT_SOURCE_DIR}/music/sfx/)
list(TRANSFORM samples APPEND .wav)
set(pack ${CMAKE_CURRENT_SOURCE_DIR}/tools/pack_samples.py)
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/samples.bin
    COMMAND ${Python3_EXECUTABLE} ${pack} ${CMAKE_CURRENT_BINARY_DIR}/samples.bin ${samples}
    DEPENDS ${pack} ${samples}
    VERBATIM
)
rp6502_asset(RPStarHopper samples.bin ${CMAKE_CURRENT_BINARY_DIR}/samples.bin)

rp6502_asset(RPStarHopper help src/help.txt)

rp6502_executable(RPStarHopper DATA default RESET default)

# The game in a web page. Without a db, a browser would forget the high score.
rp6502_web(RPStarHopper CONFIG [[
    title: 'Star Hopper',
    db: 'jasonfrowe-starhopper',
]])

target_sources(RPStarHopper PRIVATE
    src/main.c
    src/game.c
    src/player.c
    src/projectile.c
    src/enemy.c
    src/waves.c
    src/boss.c
    src/bonus.c
    src/ending.c
    src/score.c
    src/hud.c
    src/prompt.c
    src/starfield.c
    src/sprites.c
    src/input.c
    src/music.c
    src/sfx.c
    src/samples.c
    src/motion.c
    src/rng.c
)

# -O2 and -O3 don't fit into the 63.75 KB of RAM, and -Oz is a bit too slow for
# level 5.
target_compile_options(RPStarHopper PRIVATE -Os -Wall -Wextra)

# A utility for gamepads that the RIA gets wrong. See src/input.h.
add_executable(GamepadMapper)
rp6502_executable(GamepadMapper DATA default RESET default)
target_sources(GamepadMapper PRIVATE src/gamepad_mapper.c)

# The tutorial's first program: one sprite. See README.md.
add_executable(FirstSprite)
rp6502_align(FirstSprite "XRAM_.*")
rp6502_asset(FirstSprite XRAM(XRAM_IMAGES) images/Player_4bpp.bin)
rp6502_asset(FirstSprite XRAM(XRAM_PALETTE) images/Player_4bpp_palette.bin)
rp6502_executable(FirstSprite DATA default RESET default)
target_sources(FirstSprite PRIVATE tutorial/first_sprite.c)

# Tests, for ctest. Each plays the ROM in the emulator.
foreach(name play contact sound save pads)
    rp6502_test(NAME ${name}
        COMMAND tests/${name}.py $<TARGET_PROPERTY:RPStarHopper,RP6502_ROM>)
endforeach()
foreach(level RANGE 1 7)
    foreach(name boss speed)
        rp6502_test(NAME ${name}_${level}
            COMMAND tests/${name}.py --level ${level} $<TARGET_PROPERTY:RPStarHopper,RP6502_ROM>)
    endforeach()
endforeach()
rp6502_test(NAME first_sprite
    COMMAND tests/first_sprite.txt $<TARGET_PROPERTY:FirstSprite,RP6502_ROM>)
add_test(NAME readme COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/readme.py)

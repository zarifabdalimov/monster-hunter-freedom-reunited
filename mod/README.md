# Modding workspace

This repository is a fork of [mhfu-decomp](https://github.com/YggdrasziI/mhfu-decomp) (remote `upstream`).
Everything of ours that is not a change to the game's source lives in `mod/`.

Target: Monster Hunter Freedom Unite, Europe, ULES01213 v1.01 (ISO SHA-1 `b67f57e2ea0d5a31d3c58eb0c7e54c4ef47ea838`).
The ISO, `extracted/` and `ghidra/` are gitignored: they contain game data.

## Memory layout

| Address | Content |
|---|---|
| `08804000` | `BOOT.BIN` (unencrypted main executable: engine, loader) |
| `09a5f200` | one `*_task.ovl`: `game_task` in quests, `lobby_task` in village/guild hall |
| `09c19000` | `game_sub.ovl` (or `demo_sub`) |
| `09d1a180` | one `emNN.ovl` (some monsters) |
| `09d63000` | one `stageNNN.ovl` |

Overlays live in the encrypted `DATA.BIN`. Their 0x40-byte `MWo3` header is loaded into memory too.

## Build (macOS, through Docker)

    docker build --platform linux/amd64 -t mhfu-build mod
    mod/build.sh setup     # once: GCC 4.0.4, game files from the ISO, configure
    mod/build.sh           # build and compare with the original game (all switches of include/mod.h at 0)
    mod/build.sh iso       # build with our changes: build/mhfu-mod.iso
    mod/build.sh original  # the same with every switch at 0, in a clone: it must be the original ISO, byte by byte

The first full build takes about 25 minutes. `iso` needs it once, then compiles and links only what changed
(2-3 minutes for BOOT.BIN or game_task).

## Rules for changes

- Put each change behind a switch in `include/mod.h`.
- A changed function must keep its size. BOOT.BIN and the overlays call each other at fixed addresses,
  so one extra instruction moves everything after it and breaks the game. `make_iso.py` refuses such builds.
  Code of any size goes in `mod/src/` instead, see `mod/tools/extra.py` and `mod/src/hook.h`.
- Never commit the ISO, extracted files or models, textures and sound of the game.

## Tools

    uv run mod/tools/mhdata.py list|extract|verify <iso> ...        # files in DATA.BIN
    uv run mod/tools/overlays.py <iso> extracted/overlays           # named code overlays
    mod/play.sh [unite|3rd] <weapon>                                # try a weapon at once, in our build or in Portable 3rd
    uv run mod/tools/ppsspp.py <port> ...                           # live memory, buttons, screenshots

Ghidra 12.2 with ghidra-allegrex, in `$(brew --prefix ghidra)/libexec/Ghidra/Extensions` (reinstall it after a brew upgrade).
Projects: `ghidra/quest.gpr` (BOOT + game_task + game_sub) and `ghidra/village.gpr` (BOOT + lobby_task).
Close the project in the Ghidra window before using it headless:

    export JAVA_HOME=$(brew --prefix openjdk@25)/libexec/openjdk.jdk/Contents/Home
    $(brew --prefix ghidra)/libexec/support/analyzeHeadless $PWD/ghidra quest -process BOOT.BIN \
      -noanalysis -readOnly -scriptPath $PWD/mod/tools -postScript Decompile.java 09a5f280

## Changes to the game

Each has a switch in `include/mod.h`.

- `MOD_DRINK_WALK` (on): the hunter can walk while drinking or eating, there is no pose afterwards, and food uses the
  animation of drinking. Works with the skills for faster and longer eating. Not supported in multiplayer: never tried there; others would
  probably see the hunter glide without walking. Tests: `mod/tests/drink_walk.py`, `drink_skills.py`.
- `MOD_FAST_MINING` (on): quick presses of circle or square speed up the pickaxe. Test: `mod/tests/fast_mining.py`.
- `MOD_FREE_TOOLS` (on): gathering ore, bugs and fish needs no tools or bait: a label above the hunter shows it, circle starts it.
  Needs `MOD_FAST_MINING`. Test: `mod/tests/free_tools.py`.
- `MOD_GATHER_ALL` (on, `include/mod_gather.h`): at plants, honey, bones and the like `Gather` stands above the hunter; circle takes everything the spot has left at once, and
  a list shows it (Honey x4). A spot without end, as the honey nests of the training quests, fills the stack. Ore, bugs, fish and carving stay as they are. Test: `mod/tests/gather.py`.
- `MOD_WIND` (on, `include/mod_wind.h`): grass, flowers and branches sway a little in the wind. Which plants is data, `mod/wind/*.txt` (`mod/tools/wind.py`). Test: `mod/tests/wind.py`.
- Sharper first screens and menu letters: a texture pack for PPSSPP that `mod/build.sh iso` makes of the pictures in `mod/assets` (see its README). No switch, the game stays as it is.
- `MOD_CYAN_TEXT` (off): cyan text, the first test of the build.

Tests of the whole: `mod/tests/hits.sh` (every weapon against a monster), `mod/tests/item_box.py` (weapons from the item box into a quest), both from save states
that `mod/play.sh states` makes with the current build; `mod/play.sh saves` makes the save of every weapon (a minute).

`mod/ppsspp-test.sh [iso] [state]` starts a PPSSPP with its own profile for the tests, and prints its pid and port.

## References

- https://github.com/YggdrasziI/mhfu-decomp (CC0, same game version)
- https://github.com/pggkun/mhfu_damage_numbers and https://github.com/pggkun/mhfu_target_camera (example mods, US/JP addresses)

## New moves of Portable 3rd

Switches in `include/mod_moves.h`; the code is `mod/src/<weapon>.c`.

- `MOD_GREAT_SWORD` (on). Triangle after a charged slash or after the kick (SELECT): side blow with the flat of the blade, which stuns. After it:
  hold triangle with the stick to any side for the strong charge, triangle alone for a usual charge, circle or both buttons for the old slashes.
  Tests: `mod/tests/great_sword.py`, `great_sword_hits.py`.
- `MOD_LONG_SWORD` (on). R after the third spirit slash (with a quarter of the gauge): spirit roundslash, which sheathes the sword. When it hits,
  the sword goes up a level: white, yellow, red, with 5, 10 and 20 percent more attack for 300, 180 and 60 seconds; the line around the gauge
  shows it. Triangle + circle after an attack with the stick to the side: side fade slash, then circle for a thrust.
  Tests: `mod/tests/long_sword.py`, `long_sword_hits.py`.
- `MOD_FREE_CAMERA` (on, `include/mod_camera.h`). Up and down on the D-pad tilt the camera for as long as they are held, and it stays where they are let go, instead of
  five fixed views. From 66 degrees down to 28 degrees up (the game: 43 and 18). Not in the village, which has fixed cameras. Test: `mod/tests/camera.py`.
- `MOD_HAMMER` (on). All moves are those of Portable 3rd. Triangle three times: two chops and the big upswing; circle, triangle, triangle: the same with
  a swing first. R during a combo (after the swing, the second chop, the upswing) starts a charge out of it. After the first charge: circle for a swing, triangle for
  a side blow, which goes on with both; after the second: a swing. While running, the third charge is a spin that the stick steers; triangle ends it with an upswing.
  Triangle while running with the hammer on the back is the side blow. Tests: `mod/tests/hammer.py`, `hammer_hits.py`.
- `MOD_DUAL_BLADES` (on). All moves are those of Portable 3rd. R: demon mode, which uses up stamina; there triangle, circle and both buttons
  are the fast attacks, and hits fill the gauge. A full gauge starts archdemon mode (a line around the gauge): longer combos and with
  triangle + circle a short demon dance also without demon mode, each for a part of the gauge. In both modes cross during an attack is a dash.
  Tests: `mod/tests/dual_blades.py`, `dual_blades_hits.py`.
- `MOD_GUNLANCE` (on). All moves are those of Portable 3rd. Circle after a shell: quick reload, one shell back, then circle shells again, without end.
  Hold R and press circle in a combo: a charged shell, stronger. Triangle after a quick reload, after two stabs or after a down slash in a combo
  (triangle and circle): the slam. After the slam: circle fires all shells at once (full burst), triangle and circle start wyvern fire, cross hops away.
  Guard and circle reload all shells, as before. Tests: `mod/tests/gunlance.py`, `gunlance_hits.py`.
- `MOD_LANCE` (on). The buttons of Portable 3rd: triangle + circle is a sweep, alone or between the thrusts; the charge is SELECT, or both buttons
  while R is held, and ends with triangle or circle (thrust) or cross (stop). R + circle: the counter stance. A blow on the shield becomes a thrust, with
  the stick the middle one; let R go for a weak thrust, hold it two seconds for a strong one. In the guard: triangle pokes, with the stick the hunter runs
  behind the shield, then triangle strikes with it and again triangle thrusts; cross steps. Attacks also start out of a step.
  Tests: `mod/tests/lance.py <port> combos|guard|sounds` (`school`), `lance_hits.py <port> attacks|charge|guard|counter` (`popo`, a fresh start for each).
- `MOD_SWORD_SHIELD` (on). All moves are those of Portable 3rd. Triangle: three slashes. Circle: side slash and back slash; with the stick: a blow
  with the shield and one with its back, which stun. The spinning slash is on SELECT, and in a combo also on both buttons or on circle with the
  stick back. Both buttons: the new jump slash; after it triangle or circle for a lunge, or R and square to use an item with the sword in
  the hand. Triangle in the guard or late in a side hop: the lunge at once.
  Tests: `mod/tests/sword_shield.py`, `sword_shield_hits.py`, `sword_shield_sound.py`.
- `MOD_HORN` (on). All moves are those of Portable 3rd, and there is no recital mode any more: each attack puts a note on the staff. Triangle: the first
  note of the horn (with the stick: smash), circle and SELECT (handle): the second, both buttons: the third (with the stick: pound). R: a swing, then the song
  of the last notes. R again while the hunter plays: one more attack (with the stick to the left or right another one; two after a song of three or four
  notes), and the song sounds once more, which makes it stronger. The songs and their list are those of this game.
  Tests: `mod/tests/horn.py` (parts 1-4), `horn_hits.py` (1-3), `horn_sound.py`.
- `MOD_BOW` (on). The arc shot of Portable 3rd: keep triangle held to the third level of the charge, then press circle, standing or walking. The arrow flies
  high and bursts where it comes down, far in front: a blast, a column that hits five times, or five columns, which depends on the bow. It uses one coating. After a shot
  the stick walks and triangle + circle puts a coating on at once; circle twice: the second blow starts sooner. Tests: `mod/tests/bow.py`, `bow_sound.py`, `bow_hits.py`.
- `MOD_LIGHT_BOWGUN`, `MOD_HEAVY_BOWGUN` (on). Moves of Portable 3rd: cross rolls with the gun in the hand and without turning; the light gun steps back with it (stick ahead: a roll),
  and once more out of a step. After a shot or a blow, cross with the stick to a side: a step with the light gun, a roll with the heavy one. SELECT is the blow with the gun, circle
  at its end a quick shot. The heavy gun crouches with triangle and circle: circle puts a belt in (30 rounds of Normal) and shoots, held it goes on, R aims, cross stands up. Which ammunition works is ours to choose where Portable 3rd does not have the gun (`suits()`). Tests: `mod/tests/bowgun.py`, `bowgun_sound.py`, `bowgun_hits.py`.

Sounds which Portable 3rd has and this game does not (lance, gunlance, sword and shield) come from its ISO, too: `mod/src/more_sounds.h` lists them,
`uv run mod/tools/new_moves.py` takes them out, `uv run mod/tools/compare_sounds.py <weapon>` shows what is missing. Test: `mod/tests/more_sounds.py`.

## Switch Axe of Portable 3rd

`MOD_SWITCH_AXE` in `include/mod_axe.h` (on): a new weapon type, number 11, with the model, the moves and both modes of Portable 3rd.
The cat at the smithy sells it for 1000z, under Great Swd/Long Swd. Needs `MOD_NEW_FILES`. Code: `mod/src/axe.c`,
`mod/src/sounds.c`. Tests: `mod/tests/switch_axe.py` (`axe` or `sword` for one half), `switch_axe_hits.py`, `switch_axe_sound.py`, `wild_swing.py`;
against large monsters `hunt.py`, `axe_hunt.py`, `axe_damage.py`. As in Portable 3rd the sword is not stopped by a hard hide while its sharpness is yellow or better.
The training school has a quest for it, page 12 of "Weapon Usage", with lessons of the instructor and "CLEAR!!" when it
is done (`mod/src/school.c`, tests: `mod/tests/school.py`, `school_end.py`). Old saves stay as they are.

| | Axe | Sword (uses the gauge) |
|---|---|---|
| triangle | overhead chop; stick up: forward chop | overhead cut, then double cut, then cut again |
| circle | side slash; triangle after it: rising slash | rising cut; circle after a cut: rising cut |
| triangle + circle | rising slash, then circle quickly: wild swings | elemental discharge: stab, then triangle quickly, then the blast |
| R | change to the sword; with a low gauge: refill | change to the axe |

Combos, their timing, the gauge, the areas that hit, the moving parts, the sounds and the effects are those of Portable 3rd: sparks
when the parts lock, a glow in the color of the phial along the blade in cuts with the sword, the discharge with its glow and blast (`mod/src/effects.c`; `MOD_AXE_EFFECTS`
in `include/mod_axe.h` turns them off; test: `mod/tests/switch_axe_effects.py`). The shop and the smith have a category "Switch Axe", the item box sorts the axes behind the gunlances.

Each axe has the phial of Portable 3rd, which works in the sword mode and the discharge; the panel of the weapon names it. Power: blows 1.2 times as strong. Elemental: 1.25 times the
element or status of the axe. Dragon, Paralysis, Poison: that element or status in place of the axe's own. Exhaust: stuns a little; it does not tire monsters, as no monster of this game gets tired.

It needs your own ISO of ULJM05800 in the project folder and `build/p3rd/ram.bin`, the memory 0x08800000-0x0A000000 of that game
from PPSSPP (its program is encrypted on the disc). Then:

    uv run mod/tools/switch_axe.py      # writes build/new_files: name, model, moves, sounds, effects
    uv run mod/tools/new_moves.py       # the new motions of Portable 3rd for the other weapons
    mod/build.sh iso

Without them set the switch to 0. Nothing of either game is in the repository. Do not use DATA INSTALL in the game's menu.

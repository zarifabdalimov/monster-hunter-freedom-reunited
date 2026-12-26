# MHFU mod: notes for development

Goal: add new mechanics to Monster Hunter Freedom Unite (PSP, Europe, ULES01213 v1.01) in C.
Target: PPSSPP only, no real PSP or Vita. GitHub owner: `zarifabdalimov`.
This is a fork of `YggdrasziI/mhfu-decomp` (remote `upstream`), a matching decompilation of this exact release.

- Our work is on `main`, on top of upstream's commits; no merge commits on it:
  - work from another branch comes in rebased or as one squash commit (`git merge --squash`), never with a plain `git merge`.
  - update from upstream: `git fetch upstream && git rebase upstream/main`, build and test, then `git push --force-with-lease`.
- The public name is **Monster Hunter Freedom Reunited** (short: Freedom Reunited), repository `monster-hunter-freedom-reunited`. `README.md` is ours, not upstream's: if a rebase on upstream conflicts there, keep ours.
  A new feature for players gets a line in it, and a clip: a scene in `mod/tests/film.py` (original and ours side by side, same buttons in the same ticks) writes `docs/media/<scene>.webp`.
  Keep all clips below 30 MB and look at `build/film/<scene>.png` before a commit; each new version stays in the history.
- `mod/`: our tools, container and `mod/README.md` (setup, commands, memory layout). Read it first.
- `include/mod.h`, `mod_axe.h`, `mod_moves.h`: one switch per change, `#define MOD_<NAME> 0|1`. All at 0 must give the original game: `mod/build.sh original`
  checks it in a clone (`build/original`), finds new switches by itself and compares modules and ISO (equal, SHA-1 b67f57e2…). Run it after a change in `src/`.
- `src/`, `include/`, `config/`, `notes/`: upstream. Change them only for a mod, inside `#if MOD_<NAME>`.

Work is planned in `backlog/` (Backlog.md, section at the end of this file). The board: `backlog browser`. What is open or unverified becomes a task there,
not only a line in this file; this file keeps what was found out.

## Daily commands

    mod/build.sh iso                     # compile, link what changed, write build/mhfu-mod.iso
    mod/build.sh ninja <object>          # compile one file: build/ULES01213/src/<unit>.c.o
    mod/build.sh original                # all switches at 0: is it still the original game, byte by byte? (13 s, 2-4 min if a module links)
    uv run mod/tools/ppsspp.py <port> …  # live memory, buttons, screenshots

- Docker Desktop must be running. `build/ULES01213` is the verified unmodified build: do not relink it with our
  changes (plain `mod/build.sh` does, and takes over 10 minutes per large module). Use `iso`.
- For a test: `mod/ppsspp-test.sh [iso] [state]` starts a second PPSSPP with its own profile, `build/ppsspp-test`, and
  prints its pid and port. Never touch the user's own PPSSPP process, settings or saves.
- **To let the user try something: `mod/play.sh [unite|3rd] <weapon>`** (skill `try-weapon`, command `/load-save`): a save state for each weapon, in a quest, of our
  build and of Portable 3rd (`build/saves`, `build/saves/3rd`). Start from the ones of Portable 3rd to film or measure a move of the original.
- Test faster: save states in `build/ppsspp-test/states`. **`mod/play.sh states` makes `axe_village`, `popo`, `axe_quest` with the current build**, from the title of the game by
  buttons (a minute): in the village, near three Popo with the menu open, next to a Popo with 10 potions; the axe is on the back. Older ones by hand: `quest`, `school`, `village`, `start`. A state
  holds the code and the motions of its moment. `current(g)` in `drive.py` says if it is this build's (writes nothing); for an old one: `patch(g, True)`, `files(g)`, but the motions stay old.
- **`mod/tests/hits.sh [weapon ..]`: the hit tests of all weapons** (`*_hits.py`) from the current `popo`, two at a time, 3 minutes; makes the states first when the ISO is newer.
- Keys of the test profile: F2 save state, F4 load, F3 speed x10. They work only while
  its window has the focus. Without focus, through the debugger (`G.ask` in `mod/tests/drive.py`): `game.state.save {"path": ...}` (the file
  comes a moment later), `game.state.load`, `game.speed.set {"percent": 300}`. Teleport by writing the position; put items in the bag through memory.
- `PROFILE=<name> mod/ppsspp-test.sh …`: a copy of the test profile, `build/<name>`, with its own game save. Use it for everything that may save.
- PPSSPP gives a screenshot only while the CPU is paused (`shot` does it). `cpu.resume` has no reply.

## Hard rules

- **New code goes in `mod/src/*.c`** (any size, own data): `mod/tools/extra.py` compiles it with psp-gcc, links it at 0x09E00000 and puts it
  into BOOT.BIN as a second segment, which PPSSPP loads at the start. `mod/src/hook.h`: `HOOK(module, function, ours)` redirects a function,
  `ORIG(function)` calls the original, `PATCH` changes data, `MOVE(id, from, size, to)` makes the whole game use our longer copy of a table
  (every `lui` + low half that refers into it; the build prints how many). No module is linked again: a build takes 6 seconds.
  `func_<address>[_module]` and `D_<address>` need no list. A hook needs two first instructions without a jump. Not for the units that already
  changed in `src/`: those keep the old way, and the next rule.
- **Call the game by name**: `mod/src/names.h` gives the shared functions readable names (`play_motion`, `make_attack`, `sound_at`..), each a
  `#define` of its symbol. A function that a second file needs goes there. `HOOK` and `ORIG` need the symbol (`func_..`), and it is the address for Ghidra.
- **A changed function in `src/` keeps its exact size.** BOOT.BIN and the overlays call each other at fixed addresses. One
  extra instruction moves everything after it. `mod/tools/make_iso.py` refuses such a build. Compare sizes with
  `build/host-binutils/mips-ps2-decompals-size` before and after.
- Compare sections with `objdump -h`, not only the size: a float constant can add `.rodata` and move the data. Write it as
  an integer (`0x40000000` is 2.0). An empty function is 8 bytes, good to fill a gap. No unused functions are left.
- Small edits can change instruction count: `c & 0xFFFF00` is one more instruction than `(c >> 8) << 8`.
- Never commit game data: ISO, `orig/`, `extracted/`, `ghidra/`, `build/`, models, textures, sound.
- No absolute home paths in files (upstream's `tools/common/check_traces.py` refuses them).

## Finding things

- Names are mostly `func_<address>`, `D_<address>` and `Unk…` structures. The address is the one in memory, so
  Ghidra, PPSSPP and the source agree. A unit is `src/unit_<start address>.c`; overlays: `src/overlays/<name>/`.
- `include/unk_*.h` describe the known structures by topic (player, monsters, text, pad, camera, quest...).
- `notes/OVERLAYS.md`: overlay format. `notes/SPLITS.md`: map of BOOT.BIN. `notes/MATCHING.md`: how mwccpsp
  turns C into instructions, useful for keeping a size.
- Ghidra projects: `ghidra/quest.gpr` (BOOT + game_task + game_sub), `ghidra/village.gpr` (BOOT + lobby_task).
- REA (rea.tools) does not accept PSP files on this Mac; Ghidra is used directly.

## What we know

| What | Where |
|---|---|
| Text on the screen: object | `D_08A631A8`, `include/unk_text.h` |
| Text: draw a printf-like string at x, y | `func_08891474(D_08A631A8, x, y, format, ...)` |
| Text: size of the characters | `func_08890DE8(D_08A631A8, w, h)` |
| Text: draws one character, chooses its color | `func_08893894` (`MOD_CYAN_TEXT`) |
| Buttons and stick | `D_08A62C64`, `include/unk_pad.h` |
| Game state (large, role partly known) | `D_089CC438`, `include/unk_game.h` |
| Hunter: pointer | `*(0x09A4F088)`, `D_09A4F0C4->unkC[0]`, type `Unk09A652A0` |
| Hunter: position, angle, angle wanted | `unk200`-`unk208`, `unk1F4`, `unk320` (`func_088D6B00` turns every frame) |
| Hunter: health, red part of the bar (probably) | `unk2E4`, `unk41C` |
| Hunter: action (group, number), step | `unk298`, `unk299`, `unk1D5`; dispatch `func_09A67468`, group 0 `func_09A9A8E0` |
| Hunter: start an action | `func_09A67778(o, group, number, flags)`; back to standing `func_09A677F8(o, 0, 4, 0)` |
| Animation: legs / upper body | `unk324` / `unk326` (= legs + 100), tracks 0 and 1 of `unk80`; bit 0 of `unk2C`: playing |
| Animation: start both / one track | `func_088D5C74(o, id, blend, frame)` / `func_088D5C2C(o, id, blend, frame, track)` |
| Animation ids | 1 stand, 3 run, 0x31 walk, 0x196 drink, 0x197 end of drinking |
| Stick: strength, 0 none 1 walk 3 run, face it | `unk49E`, `func_09AA5EB0(o)`, `func_09A8B478(o)` |
| Item: use, number in use, effect | `func_09AA7480`, `unk694`, `func_09AAB210` (7 potion +30, 8 mega potion +50) |
| Item bag: 25 of {u16 id, s16 count} | `D_089CC438` + 0x6AEA6 |
| Actions of group 0 | 0x58 drink, 0x75 end of drinking (applies the effect), 0x5A eat, 0x71 end of eating |
| Food: eating animation, food in the hand | 0x1A0; drawn by `func_09A97138` only while `unk324` is 0x1A0 |
| Skills | `func_088D6A1C(o, id)`: 0xAD eat and drink faster, 0xAE eat longer; the active ones are 6 bytes at +0x676. Most stamina +0x62E, stamina +0x55A |
| Buttons of the hunter, just pressed | `unk484`: 0x8000 square, 0x2000 circle, 0x4000 cross |
| Animation speed | `unk80.unk10[track].unk4` (+0x94, +0xD4), 2.0 normal; `func_088D5C7C` resets it for ids not in its list |
| Gathering with a tool or by hand | `func_09AA0D08(o, mode)`: 4 pickaxe (action 0x51), 5 bug net (0x52); `unk414` = frames until the item |
| Gathering: who starts it | `func_09AA6D70`; items 0x90-0x92, 0x4C9 pickaxes, 0x94-0x96, 0x4CA bug nets; skill 0x8B gathers faster |
| Points of an area (bed, box, fishing 0x17) | `func_09AA6A18(o, pos, &angle, &b)` returns the type; bait 0x88-0x8F, action 0x4F |
| Weapon in hand | bit 3 of `unk410`; square `unk484 & 0x8000` means attack then |
| Item box on the screen | `func_08845A34` (text), `func_08845C68` (icon), `func_08845EA8` (choosing with L) |
| Selected item: slot in the bag, remove items | `unk648`; `func_088D72A4(o, id, -1, 0)`, does nothing if there is none |
| Gathering spots of an area | `func_08869570(D_08A62C7C, area)`: 24 bytes {x, y, z, radius, id, swings left, type (3 ore, 4 bugs), ..}, x = -1 ends |
| Place in the world to pixels | `func_08814674(D_089CBBE4, out, in)`, vectors of 4 floats aligned to 16; `out[3]` <= 0: behind the camera |
| Draw: icon of an item / sprite | `func_0882E0D0(ui, item, x, y, w, h, 0)` / `func_0882A9DC(ui, x, y, id)`; ids 0x32 circle, 0x33 cross, 0x34 triangle, 0x35 square, 0x36 L, 0x37 R |
| Exits of an area | list at +0x30 of the area's object (see `goto_ore.py`): area, x, y, z, radius, height, +0x24 where the hunter arrives |
| `DATA.BIN` cipher | `func_0884EA1C`, `func_0884EC3C`, `func_0884ECAC`; ours in `mod/tools/mhdata.py` |

Some menus are images (language choice, title), not text.

Assets in `DATA.BIN` (6657 files): 4552 `pmo` models, 4352 `.TMH` texture files (all decode, 10036 images), 280 sounds.
Of 4238 model packages, 3912 convert with the public `mhff` parser; most of the rest are large models, probably
monsters with their mesh in a second part. Animations and skeletons: not studied.

## Portable 3rd (goal: its Switch Axe and moves, on top of an existing weapon type)

- ISO of ULJM05800 in the project folder (`build_mod.py` finds ours by game ID). Its program is encrypted: `build/p3rd/ram.bin`
  is a dump of 0x08800000-0x0A000000 from PPSSPP. Its modules are in `DATA.BIN` (they start with `MWo3`; `mhdata.py` reads them): files 93-107 (100 game_task,
  103 game_sub), 1422-1465 one for each weapon (`we08` Switch Axe, `we11` dual blades, `we12` horn). `mod/tools/mhdata.py` reads its `DATA.BIN` (same cipher, other table).
- Motions: `mod/tools/motion.py` reads and draws both games and converts P3 to FU; the formats are described there. The keys
  are the same, the skeletons too (21 bones, other order). FU: file 81 for all weapons, 3397-3407 one for each type (3401
  sword and shield). P3: 1410 great sword, 1411 sword and shield, 1412 hammer, 1413 lance,
  1414, 1415 bowguns, 1416 long sword, **1417 Switch Axe**, 1418 gunlance, 1419 bow, 1420 dual blades, 1421 hunting horn (looks similar, not the axe). The files lie in memory as on the disc.
- **A motion that loops has the frame it goes back to in its header** (float, behind the loop flag, in both games): what comes before is played only once.
  Keep both words when a motion is converted. The wild swings of the axe (24-102) had a seam without it. At the loop point the engine says
  "over" (`PLAYING` is 0) for a frame. Test: `mod/tests/wild_swing.py <port> [p3]`, which measures the original, too.
- Motion numbers: 1000 + slot legs, 1100 body (tables 0, 1); 1400, 1500 attacks (tables 4, 5). 1001 stand, 1002 draw,
  1003 sheathe, 1401 triangle, 1405 circle of sword and shield.
- Travel: P3 moves the hunter with bone 0, FU with bone 1 (bone 0 stays empty). On bone 0 the hunter snaps back after the move.
- Models: `mod/tools/model.py` reads and draws both games (`sheet`) and makes a weapon of P3 a package for FU (`weapon`). P3
  `pmo` is version `102`, FU `1.0`; only the mesh header differs (P3 0x30 bytes with a scale each, FU 0x18: the public
  `mhff` parser says 0x20, which is wrong and hides the second mesh). Textures need no change.
- P3 weapon models: files 1466-1864; Switch Axes 1713-1738, hunting horns 1836-1864.
- Room for a model is reserved while it loads, by its number of meshes, groups and bones: a model put into memory later
  with more of them freezes the game. It must come from a file.
- Weapon model number n: file n + 0xD50 (`func_08866F6C`); weapon TYPE = `D_08978488[n]` (a byte, 553 of them; a higher number
  reads other data and the quest never starts); motions = `D_089B6540[type]`, files 3397-3407, then 3 empty slots.
  **507 and 540 are used by no weapon**; 507 (file 3915) is our Switch Axe.
- Weapon records, first u16 is the model: melee `D_08959FCC` (24 bytes, kind 5, 1150 records), guns `D_08960B9C` (28 bytes).
  The hunter's weapon: `D_089CC438` + 0x30 + 0x31 kind, + 0x32 record (464 in our states).
- Any number of further files: `build/new_files/more/<n>.bin` is file 39458 + n (`MOD_FILES`, `mod/src/files.c`).
- Files: `build/new_files/<n>.bin` goes into `DATA.BIN` of our ISO, behind the old ones (`make_iso.py`): n < 6657 replaces a file, also
  with a longer one; 6657-6670 are new, which `MOD_NEW_FILES` makes possible (a longer table, 3 constants in `unit_0884D878`).
  Data installed on the memory stick has its own table: do not use the game's DATA INSTALL with the mod.
- Weapon types: 0 great sword, 1 heavy bowgun, 2 hammer, 3 lance, 4 sword and shield, 5 light bowgun, 6 dual blades, 7 long sword, 8 horn,
  9 gunlance, 10 bow, **11 ours**, 12 the cat. Many tables have an empty row 11.
- Our code: 0x09E00000, at most 1 MB (`ROOM` in extra.py), 505 KB used. Free memory: 0x09DBB000-0x09FE0000 (the heap ends before, the stacks start behind). 0x08400000 is locked by the game in quests.

## Done

- `MOD_DRINK_WALK`: walk while drinking and eating, no pose afterwards (the bad reaction 0x198 stays), food uses the
  animation of drinking. `unit_09AA2F78.c` has 128 free bytes (its `PAD`s). Test: `mod/tests/drink_walk.py`, about a minute.
  The two skills (`drink_skills.py`, from the save `sword`): 0xAD 22 instead of 37 frames, 0xAE goes back 4 times, 28 frames more as in the original; same effect.
  **Multiplayer: not supported, never played.** From the source: message 1 of `func_09A70930` (vtable +0x54) sends every action with the place, `func_09A719B0` receives it; places also go out every
  5-30 frames in any action (`func_09A664F0`). So others should see the hunter glide while he drinks: the legs walk only on his own console (`unk1E6 == unk28`), whichever version they have.
  Tried by changing the own number (`D_089CC438` + 0x28): a foreign hunter drinks, eats, stands again, uses nothing of ours. Not tried: real messages, 0x75 and the next action so close together.
- `MOD_FAST_MINING`: each press of square or circle makes the swing 1.5 times faster, at most three times. Only the
  pickaxe. Test: `mod/tests/fast_mining.py` (moves an ore spot to the hunter).
- `MOD_FREE_TOOLS`: at an ore, bug or fishing spot a label (icon of the tool, circle, `Mine` / `Catch Bugs` / `Fish`) is
  drawn above the hunter; circle starts it without tools or bait, square uses the item (but a pickaxe or net does nothing there: TASK-36). `mod_prompt` (unit_09AA0D08)
  sets `MOD_PROMPT`, +0x7BC of the hunter, every frame, and `MOD_LABEL`, +0x7C0, a pointer to `mod_label`
  (unit_09AA6D70): that is how the item box in BOOT.BIN calls code of the overlay. Test: `mod/tests/free_tools.py`.
- `mod/tests/goto_ore.py <port> [92|100]` takes the hunter from any area of the Snowy Mountains to real ore.
- Tools: `mod/tools/sizes.sh <unit>...` compares the size of changed units with the original in seconds. `patch(g, new)` in
  `mod/tests/drive.py` writes the current code into a game started from an older save state.
- Text without room for data: `asm { .word ... }` in an empty function; the last word goes behind the return.
- To call our code from a full function: `#define` the called function to ours in that unit, with the same arguments.
- A unit with a `switch` can own jump tables in `.rodata`: keep the switch, and patch the tables too when testing live.
- Our code in game_task that calls a function of BOOT.BIN which the original module never names: add its address to
  `mod/game_task.symbols.ld`, or the link fails.
- `mod/build.sh iso | tail` hides a failure and the old ISO stays: check the exit code or the line `wrote build/mhfu-mod.iso`.
- `patch` writes only the modules that are in memory; the others come from the ISO.
- Trap in the tests: a teleported hunter lands first, which takes the next button; ask little memory in a loop, or buttons come late.
- Trap in the tests: in the training quest, running on opens a message of the instructor, which stops the game until O.

## The Switch Axe in the game: weapon type 11 (`mod/src/axe.c`, switch `include/mod_axe.h`; not in mod.h, which makes more modules link)

- `uv run mod/tools/switch_axe.py` makes everything from the ISO of P3 (`build/new_files`, `axe_*.raw`), then `mod/build.sh iso`.
- **All 71 axes of P3**: axe k is weapon record 1150 + k, model m (0-25) is model 553 + m; both tables are our longer copies
  (`mod/src/axe_tables.c`: records, recipes, forge list, types, sound banks, sharpness, names, descriptions). Record 733 is the first axe we had,
  now equal to axe 2, for old saves. `mod/tools/axe_recipes.py`: materials of P3 that FU does not have become others, by our choice.
- A weapon model of FU has a place of 22528 bytes, axes need up to 23456: all weapons are loaded at 0x09DC0000 + 0x6000 * player.
  The village compares the number of the loaded file with model + 0xD50.
- Shop: Old Yukumo Switchaxe 300z, Bone Axe 1000z. Smith: create Yukumo Switch Axe, the others are upgrades. The smith counts the items of
  the box (`D_089CC438` + 0x4A0 + 0x3F28, 24 of {id, count} is the bag of the village).
- In save states from before, the slots of weapons have the old size: a second change of weapon shows none. Not after a real start.
- The parts of the axe (`shown[]`) are placed by `parts()` in quests and by `h_weapon_village` in the village and the house, where `parts()` never runs.
- Training school, "Weapon Usage", page 12 (`mod/src/school.c`, module `arcade_task`): quest 20019, the long sword's (20011) with other texts, weapon and lessons.
  The menu finds quests by number in one file (offsets at the start; a quest: +0x14 texts by language, +0x18 number, +0x30 what it lends). The quest itself is a file
  of its own, table `D_089A7CE8[7]`, row 0x089A7B40, with a checksum: ours is changed after loading (`func_08870AEC`). Test: `mod/tests/school.py <port> axe|sword` (`school`).
- Its end: `mod/tests/school_end.py <port> clear|fail|giveup` (`school`). Giaprey are kind 0x23, areas 99, 94, 93, 92, 97; the quest is lost at the third faint, as any other (its result page counts them). The save question comes after each: no.
- **Finished quests**: a bit each at `*D_089CC438` + 0x4428, 512 of them, by the place of the number in the list `D_0899C0A8` (504, ends with 60000), only through `func_0884FDC4`. The 8 behind
  are free in every save: 504 ours is finished ("CLEAR!!", `func_09A69A78` of arcade_task), 505 its lesson was seen, 506-511 are still free.
- **Lessons of the instructor**: by quest - 20000, tables up to 18: `D_089B12A0` what opens at the start, `D_089B152C` first flag and count, `D_089B1630` rows {title, pages}; read by `func_08896C10`, `C2C`, `C58`
  (title), `CA0` (page), `CF8` (pages), which we hook for 19. A page: 7 lines of 46 characters; ~C03 green, ~C05 yellow, ~C06 orange, ~B00 circle, ~B01 cross, ~B02 triangle, ~B05 R.
- Tests in the training school: `lend(g, axe)` in `drive.py` makes the quest lend any axe. Tests: `mod/tests/switch_axe.py <port> axe|sword` (state `school`: moves, modes,
  gauge), `switch_axe_sound.py` (`school`), `switch_axe_hits.py` (state `popo`: damage, run, roll, sheathe), about a minute each; they can run at the same time.
- `moves[]` in axe.c are the actions, `nexts[]` what follows them (button, stick, first and last frame), `rows[]` the attacks (first frame, length, power),
  all from P3's `we08`: actions are group 4 there, motion 1100 + slot. `BOUNCE` must stay action 3 (`func_09BAE130` starts it).
- `we08` (base 0x9E46F80): function of each action 0x9E506F0, steps {motion, blend, from, turn / row} 0x9E50034-0x9E5026C, what follows
  0x9E4EEE0-0x9E4F9C0 (22 bytes: group, action, flags, code, 3 arguments, condition, from, to, early), sounds 0x9E47D6C.
- Gauge of P3: reload +40 (below 42), cut -4, stab -11, each shake -3, blast -20, +5 each 150 frames outside of the sword mode.
- Discharge: stab 1422, triangle in frames 82-102, loop 1423 (4 presses in 30 frames go on, twice), blast 1425; too few: pull out.
- Hunter for us: +0x7C4 (`Axe`: mode, morph). Gauge +0x1140, 0-100, drawn as the spirit gauge. Buttons: `func_09BAD868` 1 triangle, 10 circle,
  3 both, 4 R; it loses presses during the short stop when a blow lands, `button()` in axe.c does not.
- An action starts with `vfunc_6C(1, number, 4)`; type decides in `func_09A8ADB8` (attack), `func_09AA8750` (weapon drawn), `func_09AA83D8` (R).
  An attack: `func_09B62E48(D_09C18FD0, p, row, 0)`, rows `D_09BFBEF8` (24 bytes); where it hits: `D_09BFBEA8` by byte 0xA, struct `Shape` in axe.c.
- Morph: `func_0886477C` (draws a group of a model) reads a matrix of 4x4 at bone + 0x50; it contains the scale of the model (+0x10 of its header).
- The parts follow the frames of the motion (`parts()`, tracks `swordOut`.. in axe.c), copied from P3: its game_task `0x9D0D3C8` picks tracks by the
  number of the body motion: 1140 to the sword (74 frames), 1141 to the axe (88), 1142 / 1143 the same, short, inside combos; 1002 draw,
  1003 / 1009 sheathe, 1112 draw attack. Tracks in BOOT.BIN at 0x89F1CD0-0x89F2A00, poses at 0x89F12B0 (0x1B0 for each kind of axe,
  byte 7 of the weapon's data): axe, sword, on the back; 4 bones each {scale, turn, place}. Bone 0 of our model is the shaft, which slides 100 on the back.
- Which hand holds the weapon: `func_09A92128` (0 left, 1 right, 2 back; result at +0x7F2). Place and turn, 6 floats for each type: `D_089AD418` left,
  `D_089AD520` right, `D_089AD628` back. The axe goes to the left hand to draw, to sheathe and for the discharge, and hangs on the waist (bone 9, others bone 10).
  P3: hand `0x9E4A884` of `we08`, drawing `0x9D11058`, result at +0xD86. **The number is a frame of the game (2 of the motion) ahead of the pose that is drawn** (in P3 it is not), and a blend
  is still half done: with the frames of P3 the axe sat in a hand that was not there yet. So the running draw attack has 4 and 32 for P3's 2 and 30. Standing draw and sheathing keep P3's frames (not filmed).
- Where the game has no row for type 11, `AS_LONG_SWORD` calls it as type 7.
  Menus that only want a type (`h_menu`) still get 7, but for the lists and names below.
- Attack in menus: raw attack (+0xA of the record) times `D_0893ABBC[type]` / 100, read in five places and only for the eye: +0x420 and the damage stay the same with any number there. **P3 shows the
  bare raw attack for every weapon** (50 for the first axe and the first great sword). Ours is 540, the 5.4 of the series, so 270 for that axe.
- Weapon record 24 bytes: u16 model, u8 rarity, u32 price at +4 (the shop shows it, crafting half), u8 sharpness (probably) at +9,
  u16 attack at +0xA, order in lists (probably) at +0x15. Records called `dummy` are free: 233, 265, 374, 472, 591, 667, **733 (ours)**,
  862, 935, 936, 1004, 1085-1087, 1146.
- Names: file 19 (English only), offsets at 0x23D4B, one u32 for each record, from that address. Other languages have other files.
- Weapon shop: `D_09B07048_lobby_task`, {u16 kind, u16 record}, ends with 0xFFFF; its six lists were the same, the first now has
  the room of two (15 entries free). Recipes: `D_0894F9C4`, 28 bytes for each record: 4 x {item, count}, upgrades from +0x10.
  What can be crafted without an upgrade: `D_0894932C`, 26 bytes {u8 0, u8 kind, u16 record, 4 x {item, count}, ..}.
- Damage to a Popo (102 health): 18-33 a slash, discharge 25, then 9 for each tick, 72 at the end.
- Constants of P3's game_task: read them from `build/p3rd/quest.elf`, `ram.bin` has zeros there.
- Not done: multiplayer, recipe, the other 25 models (1730 has its parts in another
  order: the wrong ones move).

### The axes in menus (`axe.c`, "a sixth category")

- Shop `func_09A9FC10` and smith `func_09AA1B70` have one object, `*0x09B23698` (`Unk09B23698`): +0x21 step (3 categories, 6 list), +0x26 category, +0x27 how many, +0xC ids of their texts, +0x48 lines, +0x6C the list (16 bytes, kind +0xA, record +0xC).
- Categories: texts `D_09B04E28` (both menus), two weapon types each `D_09B078F0`; from 4 up the code takes all of kind 6. Lists are filled by `func_09AA03E0` (shop) and `func_09AA2558` (smith): for category 5 they see
  category 0 with the type 11. The smith's list to improve weapons is the box, without categories.
- The box has no categories: Sort (select, then yes) orders by `D_09B0B0F8[type]`. Name of a type (status): `D_089AC8AC[type]`. Texts of the village come from `func_09A7B720`, others from `func_088514AC`; 0xFFF1 is our "Switch Axe" in both.
- Test: `mod/tests/menus.py <port>` (`axe_village`, 1.5 minutes): `+file` writes the lists, `=file` compares them with those of another build.

### Phials (`charge()` in `axe.c`, applied in `h_shape`; `axe_phial(p)` gives the number)

- Numbers of P3: 0 power, 1 element, 2 paralysis, 3 dragon, 4 exhaust, 5 poison: byte +0x13 of the record in both games (P3 0x898D5D4, 28 bytes each). FU copies it to `+0x5F5` of the hunter by itself, P3 to +0x5AB.
- P3's code is 0x9CEC59C of its game_task, only for blows of the sword and the discharge: power x 1.2; element or status that the axe shows x 1.25; dragon, paralysis, poison: their own **in place of** what the axe has,
  with the hidden value (below 0 in P3's record: +0xF element, +0x11 status), at least 1. A status comes with every third blow. Exhaust, every third too: stun 5 and |+0x11| fatigue.
- The hidden value is byte +0x17 of our records (free in FU). **No fatigue: FU's monsters have none**, so exhaust is only the stun.
- The object of an attack: FU `*(*0x9C18FD0 + 0x502C)`: +0x1E power (a byte), +0x28 flags (0x10 fire, 0x20 water, 0x40 thunder, 0x80 ice, 0x100 dragon, 1 sleep, 2 poison, 4 paralysis), +0x2A value, +0x30 stun.
  P3 `*(*0x9DAB1C0 + 0x502C)`: +0x28 power (float), +0x38 flags (**0x80 dragon, 0x200 ice**), +0x3C value (float), +0x45 stun, +0x52 fatigue. Read in both with the same axes: equal, but for whole numbers (12 for 12.5).
- The panel of a weapon: `func_0881EE84`; the phial stands where the gunlance has its shells (`h_element`). P3 writes text 0x2E0 + phial there (0x884CE48).
- Test: `mod/tests/phials.py <port> [axe ..]` (`popo`), two or three axes a minute.

## The Switch Axe against large monsters

- Tests: `mod/tests/hunt.py <port> <quest> <file.ppst>` (state `axe_village`) takes the chief's quest and makes a state in front of the monster; `axe_hunt.py <port> bounce|discharge|hurt|end|whole`
  starts from it. The number of the quest is a u16 at `*D_089CC438` + 0x6AF12: another one written before the gate gives that quest (10110 Yian Kut-Ku, 10210 Daimyo Hermitaur, 10312 Basarios);
  the loading screen shows the old title.
- A large monster is an object like the hunter: +0x1E8 kind (6 Kut-Ku, 0x16 Basarios), +0x29A area, +0x2E4 health, +0x94 / +0xD4 speed of its motion: 0 holds it. Not while it roars: the hunter stays in the pose.
- **Bounce**: +0x397 is the result of a blow (1 bounce), +0x5F2 the level of sharpness (0 red, 1 orange, 2 yellow..), counted again at each hit from the units at +0x10F2: write both. In P3 nothing stops
  the sword at yellow or better, nor ever the stab, the shaking and the blast (0x9E49E70 of `we08`); the axe bounces. P3: level +0x5A8, mode +0x14A3, bounces are motions 1221 and 1223.
- Many hits in a row stun the hunter: action 0x13 of group 2, motion 26, which puts the weapon on the back; so the axe is in axe mode afterwards. That is the game's, not ours.
- Damage a second on a held Popo, attack 70 (rarity 0 has it in both), yellow (`axe_damage.py`): axe 11-13, sword 13-14, discharge 14 (102 in 7.2 s); long sword: cuts 10-11, spirit slashes 18, which use up the gauge.
  A Kut-Ku of 960 health took 202 blows and 20 minutes with that axe, by a script that gets hit 87 times.
- **PPSSPP's debugger can hang**: a `memory.read` that waits for ever (`Core_RunOnCPUThread`), while the game runs on. `G.ask` opens a new connection and says so. Such a PPSSPP does not end by a plain `kill`:
  its port closes and the process stays. Wait 2 seconds, then `kill -9` that pid.

## Portable 3rd as the reference: film both games, then compare

- A save state holds old code: `patch(g, True)` first, or the film shows the mod of last week. This happened.
- States of the test profile: `p3_axe` (quest, axe drawn, sword mode), `p3_gate_axe`, `p3_select` (character screen, for other weapons). There the hunter is
  at 0x944C9E0; at +0x38 {1, kind, u16 record}: 5 great sword, 6 sword and shield, 7 hammer, 8 lance, 9 heavy bowgun, 11 light bowgun, 12 long sword,
  13 Switch Axe, 14 gunlance, 15 bow, 16 dual blades, 17 horn.
- Modules in memory of P3: game_sub 0x9BFAE00, game_task 0x9C57C80 (name at +0x20 of each; `demo_task` there at the title).
- In `p3_axe` the hunter is the object 0x9541310 (another address in other states: look for its motion): +0x62 weapon type, +0x80 position, +0x18E motion,
  +0xF74 frame, +0x152C gauge.
- Measured, equal in both: triangle and circle together again and again repeats the stab; only triangle goes on to the shaking and the blast.

## Sounds

- Format of the banks: `mod/tools/sound.py`. A sound = slot (1 common, 2-5 the hunters) + number in a table (`dbsT`) -> program, note -> recording.
- `func_09C55950(p, frame, number, 1)` plays at a frame of the motion, `func_09C55F28(p, frame, 0)` a step. Voices are numbers 0x20-0x2B.
- FU: `D_089A989C[model]` {Head, recordings} a bank for each weapon MODEL, `D_089AA140` voices; loaded by `func_088DBF3C` with `func_08880A70`,
  table 0x1257 for all. Room for each hunter: 0x1CA00 recordings, two Heads of 0x800, a table of 0x1000.
- P3: tables at 0x89E4130 (weapon type: `dbsT`, then {Head, recordings}; type 8: 2327, 2329, 2328), then the models (axes: 2331-2379 odd, data before it).
- Ours: the recordings lie in our code, `func_0887FF74` makes one Head of all banks, and we change the places in it. The axe: numbers of P3 + 0x30.
- Other weapons (`mod/src/sounds.c`, `more_sounds.h`: a list of P3's numbers for each weapon, `new_moves.py` takes them from the ISO): they keep their bank of FU
  and get a third Head with program 2 (FU: 0 weapon, 1 voice) and up to 15 numbers from 0x30 on, when the bank is loaded, for each of the 4 hunters. All together 74 KB; our code is 299 KB of 512.
- **Most sounds of P3 are in FU already**, recorded at another rate: `uv run mod/tools/compare_sounds.py <weapon>|hunter` finds the number by correlation (0.9: the same).
  Bytes never agree. Program 0 of P3 is different for each model; compare the models that both games have.
- "Shouts" (`func_09C55830`, P3 `0x9C28A74`) are blows and swishes that all hunters share, slot 1, table 5435 (P3: 2697, Head 2696, recordings 2698).
- Traps in a bank: byte 5 of a sample is the note at which it sounds as recorded, so a split cannot move to another note without it. The same sounds are 1.35
  times louder in the banks of FU. **Which recording is played says nothing about pitch and volume**: read them at 0x088A4424 (`s1`: +0x14 pitch, 4096 = 44100 Hz,
  +0x24 recording, +0x10 volume; only when +0xC has 0x4000). The registers a0, a1 are wrong in the log of a breakpoint at the start of a function, and numbers there are hex.
- To call a function of the game from a test: `call()` in `mod/tests/more_sounds.py`. The game must stand still when a breakpoint is set.
- PPSSPP writes no WAV here (`DumpAudio`), and a second PPSSPP is silent. To check: a breakpoint that logs at `__sceSasSetVoice` 0x0890E1A8.

## New moves of Portable 3rd for the other weapons (`include/mod_moves.h`, a switch for each weapon)

- `uv run mod/tools/new_moves.py` puts the motions into the motion file of the weapon (free slots of tables 4, 5), `mod/src/<weapon>.c` has the
  code, `mod/src/moves.h` what they share. `axe.c` owns the hooks both need and calls `moves_row`, `_tick`, `_sounds`, `_gauge`, `_hand`.
- **Film the original**: state `p3_gate_axe`; before the quest starts write the kind of weapon (5 great sword .. 17 horn) into the byte
  0x9B48A46 (record 1 of any kind). Then square, and start / cross until the hunter at 0x9541310 moves. Compare travel, angle, frames.
- Great sword done (`MOD_GREAT_SWORD`): powers are those of P3 (equal for the old moves). The table of its actions starts at 0x9E4E5B4. Charge: time
  `+0x672`, level `+0x60E` (`func_088D1BA8`: 30, 60, 80), speed of the motion `+0x69C`, glow `func_09CB4458` kind 8 ends when the motion is not a charge.
  Buttons `+0x1120` pressed, `+0x1124` held: 1 circle, 2 triangle, 3 both. The kick is SELECT.
- `mod/src/moves.c`: one table with the weapons; a new weapon adds a `Weapon` {rows, count, tick, sounds, hand, gauge}. The motion file may have 347572 bytes.
- Dual blades done (`MOD_DUAL_BLADES`): all moves are those of P3, as tables (`mod/src/combo.h`: what an action shows, when it hits, what may follow).
  **The next weapons should use this engine.** Demon mode is bit 0x10 of `+0x410`, the gauge `+0x1140`, archdemon mode a byte at `+0x7C4`. The line around the
  gauge is our own sign for archdemon mode; P3 shows it with effects, which are missing, like the red glow of the blades. Hands: P3 shape 0 = FU 9 (bone 14), 1 = 0xA (bone 18).
  Tests: `dual_blades.py` (`school`), `dual_blades_hits.py` (`popo`). Motions of FU that nothing uses any more give their place to new ones (`UNUSED` in `new_moves.py`).
- **Trap: `+0x33D` "the blade hit something" stays set until the next blow is made.** An attack whose first blow is not in step 0 must clear it, or it takes the old hit
  as its own (`func_09A8B550`), starts again and never hits: only the first attack of a fight worked. The school shows nothing of this, only a test with a monster.
- `+0x5F2` is the level of sharpness. Two blades need bones at `+0x1094`; without them the game stops (tests that only change the weapon type).
- Films: set `game.speed.set {"percent": 20}` in both games, or a picture costs so many frames that the two have hardly one frame in common, and presses get lost.
- Gunlance done (`MOD_GUNLANCE`): tables of `combo.h`, FU's own actions 0-0x1D are translated by `ours[]`; reload, wyvern fire and the click stay the game's code. P3 `we09`
  (file 1450): steps 0x9E4F720-0x9E4FCD0, code of stabs 0x9E4A5CC, shells and burst 0x9E4A84C, charge 0x9E4C9F0, slam 0x9E4CDB4; frames of the burst 0x9E4F7E0, powers of shells 0x9E4F634. Tests: `gunlance.py` (`school`), `gunlance_hits.py` (`popo`).
  Shells `+0x67C`, most `+0x67D`, wyvern fire cools down `+0x672` (3600), kind and level `+0x5F5` (% 3: normal, long, wide). A shell is an object of its own: `func_09BB4D20` makes it,
  `func_09B9C178` sets its damage (`+0x1E`) in its first frame, there is our factor for charged shells and the burst; the attack of the weapon does not count.
  In the run the hunter moves 4 a tick by code, in a hop 9 to the side by code (`func_09AA4170`), so their motions are not the whole way.
- Travel of a motion: `func_08863B70`. While a motion blends in, it stands at its first frame but the hunter already moves, more than in P3 if the motion starts fast:
  a negative blend stops that. Flag 0x20000 of `+0x288` switches the travel off (then call `func_088652DC`, which places the model): P3's charged shot stands still from frame 14.
- `play_motion` works one tick late: in the tick of the call `AT` and `PASSES` still see the frame of the motion before. With a motion speed other than 1 `PASSES` can miss the first frames.
- R and circle pressed together for only 1-2 ticks give a plain shell, in P3, too. A test holds them 3 ticks or more.
- Motion file too long: `THIN` in `new_moves.py` leaves out keys that change nothing one can see.
- Hammer done (`MOD_HAMMER`), see "The hammer" below. Its charge is the game's own: levels, times, walking and stamina are the same in both games.
- Lance done (`MOD_LANCE`, `mod/src/lance.c`; P3 `we03` file 1434, motions 1413; FU type 3, motions 3400): P3's motion 1:n lies in slot 0x20 + n, `M(n)`.
  Its lists: 0x9E4C870.. (22 bytes), blends and frames 0x9E4B8D0 (0x20 each) and 0x9E4D71C.., the blow on the shield 0x9CF4F74 of its game_task, the pushed hunter 0x9D15A1C.
  FU's functions: buttons in the guard `func_09AA8F10`, holding it `func_09A8DB90`, steps `func_09AA4170` (0x6B-0x6E), a guarded blow `func_09A6CA90`, pushed back
  `func_09A8D1C0`, the charge `func_09BA71F8` (stays; we only change what buttons it sees). Whether a blow is guarded: `func_09A6C868`: flag 0x8000 (`set_flags`), 75 stamina, from the front.
  P3's stamina numbers are twice those of FU. In P3 the shield accepts only the counter while it goes up (motion 1005), the rest from 1006.
- **Make a blow on the shield without a monster**: stop the CPU, write type 1 to `+0x3CA`, damage `+0x3B8`, strength `+0x3CC` (below 40 light, 50 and more throws back), angle `+0x360` = own
  angle + 0x8000, 1 to `+0x285`. P3: `+0x1FE`, `+0x1EC`, `+0x14F1`, angle `+0x14F2` = own angle (no turn), `+0x21D`. Stamina: FU `+0x55A`, maximum `+0x62E` (it sinks with
  time: old states fail to guard); P3 `+0x510` float, maximum `+0xBBA`. A Popo attacks only after it was hurt.
- **Trap: `play_motion` of the motion that plays already, with a blend, inside one action** puts the hunter back by what it had travelled. Use blend 0 there.
- **Trap: to test a switch at 0, start from `school`**: `patch` writes only units that differ from the original, so hooks of a switch that is off now stay in an older state and jump into nothing.
- Lance, running draw attack: one blow, made when the short motion starts (1010, P3 1130), as in both games; it lands in that motion, never in the thrust after it. Seen at frame 42 in ours and in FU's own, 36 in P3.
- **Trap in the tests: "up" of the stick follows the camera.** After a teleport tap L and wait half a second before a run, or the hunter runs past the monster. From too near (below 190 to a Popo) it slides around the body.
- P3 has small monsters to hit in the area behind area 1 of `build/saves/3rd`: objects 0x9E871A0 + 0x5180 * n (4), place +0x80, angle +0x74, health +0x246.
- Missing on the lance: effects (yellow glow of the strong counter, ring of the shield).
- Sword and shield done (`MOD_SWORD_SHIELD`, with `combo.h`). `we01`: rows 0x9E49C80 (28 bytes), shapes 0x9E49F04 (those of FU), steps 0x9E49FAC (6 bytes), what follows
  0x9E4A1B8-0x9E4A9AC. New motions lie in free slots 0x12-0x1E, the old ones stay: with the switch at 0 the weapon is the original without other files.
  Traps, for the next weapons too:
  - **The first frame of a row is a frame of the motion in P3, in FU it counts from when the attack is made.**
  - An action of ours begins two ticks (4 frames) after it is asked for, in P3 at once: `from` and `early` of a link are 4 less than those of P3, `to` 2 less.
  - P3 revised old motions a little (1, 2, 6): compare the travel before an old one is kept. `turn_with_stick` does not turn the hunter, `face_stick` does.
  - The game's own actions 0-12 (`ours[]`) start from the sheath, the guard and a hop; the hop (group 0, 0x31, 0x32) keeps its triangle in `unk1D6`.
  - Row of FU: byte 9 is the kind of blow (1 blunt, 2 cut), byte 10 the shape, byte 20 the stun. At a hit 0x09C44C48 adds stun * percent of the zone (its byte 9) / 100
    to the monster's `+0x394`. A Popo has 0 percent. Bytes 21, 22: the late part of a swing is weaker.
  - Item with the sword in the hand: `use_tool(p, 2)`, `use_item(p, 0)`, then bit 0 of `+0x674`. A guarded blow of middle strength: `func_09A8D1C0`.
  - Tests: save state `quest` has a sword and shield and runs the unmodified code, too (`patch(g, False)`); `school` does not.
- **Hunting horn done (`MOD_HORN`)**, P3 `we12`: actions 0x9E4F7D0, sounds by motion 0x9E4F3C4, steps from 0x9E4EC30, what follows from 0x9E4D944, attacks 0x9E4D494. Hunter
  of P3: +0x18D action, +0x5F time of the song (75 ticks, effect at 45, R from then on), +0x5CA the song, +0x1422 count and +0x1424.. notes, the newest first.
  Tests: `horn.py <port> 1-4`, `horn_sound.py` (`school`), `horn_hits.py <port> 1-3` (`popo`).
  - FU: notes +0x1102 count, +0x1103.. (newest first; the staff draws them from there), cleared every frame unless `func_09BB0EE0` says otherwise; `+0x5F5` notes of the
    horn, `D_089B7E18[n]`; songs `D_09C0BC38[47][4]` (| 0x80: not this note, no note of its own: it does not count for the length); `func_09BB11B0(p, song, 0)` the effect, a
    second time stronger: level +0x5F7, time +0x6A0. `func_09BB0FC8` adds a note and plays the song at once, so ours does not call it. Actions of type 8: `func_09BAE378`.
  - The stick to a side: P3 takes 45 degrees around it, `func_09A8B690` of FU 67.
  - **P3 has two kinds of change between motions: FU stops the new one meanwhile, P3's other kind lets it run** (blend 16-20, 0.3 s of difference): `blend2 | RUNS` in combo.h.
    An attack starts later by the length of the change (`+0x334`, `func_09B68318`), so with RUNS it is made one frame later with 0 there; else the swing passes without a hit.
  - The lists of P3 name a roll out of the end of a song (1117), the running game does not allow it.
- Tests: `@80` in `moves()` also fits the motion before; wait for the new one with `-@10` first. Restart the emulator after each `build.sh iso`: it has the old file table.
- Bow done (`MOD_BOW`, `mod/src/bow.c`; P3 `we10` file 1454, motions 1419; FU type 10, motions 3407). New in P3 is only the **arc shot**: triangle held, circle at the third level
  (charge time `+0x672` / 30 >= 2, P3 takes the press 2 frames early), action 4:11, motion 1122 (92 frames, arrow at 18). The arrows of both games have the same table of data.
  - Arc arrow, P3 0x9E4900C: 68.2 degrees up, speed 129, -6 each frame, about 1300 high and 1900 far; it bursts only when it falls. Type of a P3 bow: byte 4 of its record (0x89891DC, 80 bytes):
    0 one blast (35), 1 a column (7, five times, every 4 frames), 2 five columns one after the other (7 each). Bursts: class 0x73, frames and hits 0x9E4E800, rows 0x9E4E838.
  - **FU's records have no arc type**: `known[]` in bow.c has the bows that both games have, the others get the type that most P3 bows with the same kind of shots have (our choice).
  - A shot of FU is an object of 0x100 bytes in the list `D_09C18FD0` + 0x502C: +0 table of functions, state `+0x78` {0, offset in the table, 0} (0x20 start, 0x24 each frame, 0x28 end, 0x2C hit,
    0x38 delete), +0x40 place, +0xA0 speed, +0xB0 gravity, +0xC2 frames, +0xE0 what an arrow keeps. The table is `D_089BD72C`; **slot 0x14 (`func_09B8CF60`) puts the arrow into the list of what is
    drawn: without it the arrow flies and hits but nobody sees it.** `make_arrow`, `load_attack` (a new blow), `arrow_strength` in names.h.
  - The arrow in the hand is drawn by the number of the motion (`func_09A97138`): a new motion needs a hook there. Coatings: items 0x82-0x87, in hand `+0x5F6` (0xFF none), chosen `+0x686`.
  - Follow-ups of P3: stick (0:3) or triangle and circle (coating, 1:11) from frame 40 of a shot, 106 of a blow, 110 of the second; the press counts from 20 (blows 10) frames before, not earlier. Second blow at once in frames 34-64.
  - **Numbers of actions are not those of FU**: P3's 4:0D is the walking charge, 4:10 FU's 1:0D, the blow out of the sheath (R, triangle and circle with the bow on the back; 239 far, ours 232, the run-up is FU's own).
  - Aim up and down: R held and the D-pad, `+0x67E` (P3 `+0xC12`), -100 to 100 = 7 degrees; the arc puts it back to 0, a normal shot does not. A P3 save under a roof (`3rd/bow`) ends an arc after 2 frames: go to (208, -380, -1132).
  - The hunter's matrix lies in the object at `+0x10` (`(f32 *)p->unk10`), it is no pointer: read as one it moves the hunter by 150 into a fixed direction of the world.
  - Not like P3: the arrow in flight is FU's normal one (P3 hangs a jar on it), blast and dust are effects of FU. Tests: `bow.py`, `bow_sound.py` (save `bow`: `mod/play.sh saves bow`), `bow_hits.py` (`popo`).
- Long sword done (`MOD_LONG_SWORD`): spirit roundslash (R after the third spirit slash), levels, side fade slash. Power: FU's numbers are about
  1.2 times those of P3 for the same move, so ours are raised too. Tests: `long_sword.py` (`school`), `long_sword_hits.py` (`popo`).
- Modules of P3 for player 0 have base 0x9E46F80, code from 0x9E47000: file 1422 `we00` great sword, 1426 sword and shield, 1430 hammer, 1434 lance,
  1438 bowguns, 1442 `we07` long sword, 1446 `we08`, 1450 gunlance, 1454 bow, 1458 dual blades, 1462 horn. In each: a table of actions (small
  functions that set arguments and jump), a table of sounds by motion - 1002, rows of attacks (28 bytes: first frame, length, power,
  ..; the code counts them from 1), lists of what follows: 22 bytes {group, action, flags, code, 3 arguments, condition, from, to, early}, ends with 0xFF.
  Codes: 0x19 a button (numbers are set in the function near 0x9E47300), 0x16 a held button, 0x8000: with a condition (0x20-0x22: the gauge has enough).
- P3 motions with no like in FU: great sword 13, sword and shield 8, hammer 14, lance 15 (1:13 is used by nothing), gunlance 13 (all done), bow 1, dual blades 18, horn 23, bowguns 28.
- FU: attack of the hunter `func_088D8ED4` (+0x420, every frame), not `func_088D8DF4` (points of skills). A weapon's actions: `func_09A8ADB8` by
  type, long sword `func_09BAAEF8`, what follows `func_09BAD8E8(p, from, button, only ask)`; a hit fills the gauge with `func_09BAE1F8`.
- Tests with a Popo: it turns by 45 degrees within one attack and single blows then miss; `Popo.still()` holds place and direction in ONE write (two more requests in that loop made the buttons too late).
- One function, one `HOOK`: a second weapon that needs the same one gets a member in `Weapon` (as `pushed`).
- Tests: buttons in the stop of a blow are lost; tap L before a move that depends on the stick, the camera turns after a teleport.

## The hammer (`mod/src/hammer.c`, P3 `we02`, base 0x9E46F80)

- P3: sounds by motion 0x9E4DB10 (253), then a jump table of what a blow's result does (0x9E4DE80: actions 4, C, E, 10, 12-14 never bounce), then
  **the actions at 0x9E4DF7C, index = `+0x18D`** (58; numbers counted from 0x9E4DF04 are 0x1E too high). Rows 0x9E4BEB0, counted from 1; the ground of the third charge has its own, 0x9E4CBAC.
- What follows: 0x9E4CB28 (1:01), CAB8 (1:02), CA34 (1:02 after 1:09), CA08 / C984 (1:0c, then its end), C914 (1:0b), C838, C7B4 (1:22), C6D8 (1:05), C5D0 (1:23), C578 (1:06), C4F4 (bounce).
  Third number of an entry: the greatest turn to the stick (0x1000 = 22 degrees, 0: none), `turn` in `combo.h`. FU's `turn_with_stick` only clears flags.
- Charge: time `+0xC02`, level 0x9E47464 (30, 60 ticks), attack of each level 0x9E4D9C8: standing actions B, C, 10, moving D, E, 12. Attacks C, D, E add 18 (E 27) x cos(90 degrees x frame / 24)
  to the way for 30 frames, with **the frame of the tick before** (else 22 too short). FU: actions 3, C-E charge, 4 running, `+0x672`, `+0x60E`.
- Spin: level + 2 turns, at most 5, counted at frame 44; triangle works there: 1:24 in the first two, 1:0b later. Steering: with the option "relative to the hunter" (`unk6ADE4` = 1,
  P3 `*0x8AACE80` + 0x5FBE0) a quarter around each side; FU's `stick_side` takes more.
- FU motions: file 3399; 1:02, 04, 06, 0c, 0d, bounce and charge are the same in both games, 15 new ones lie in slots 0x20 + n. Seven old ones gave their place, so
  **with the switch at 0 `make_iso.py` leaves the old file** (also for the other weapons with new moves).
- **Effects hang on motion numbers**: `func_09C45100` (game_sub) makes dust for 0x57B and 0x583; a new motion gets none, `sounds()` calls it. The next weapons: look there first.
- Damage to a Popo: 0.70, 0.35 or 0.22 for each point of power, by the part that is hit. Tests: `hammer.py <port> [1|2|3]` (`school`), `hammer_hits.py <port> [1|2]` (`popo`).
- Not ported: P3's effects (glow and dust are FU's), its R with the weapon on the back (motion 66, no move of the hammer). Not tested: large monsters, multiplayer, the two charge skills.

## The bowguns (`mod/src/bowgun.c`, both types; P3 `we04` file 1438, base 0x9E46F80, motions 1414 heavy, 1415 light; FU types 1 and 5, files 3398, 3402)

- New: roll 0:0b with the gun in the hand, never turning; cross to a side out of a shot or out of the blow (light steps, heavy rolls); circle in frames 48-68 of the blow for a quick shot (1:22);
  the blow on SELECT. Light: step back 0:0e, once more out of a step, 1:23 first out of the blow. P3's 0:0b-0:0e are motions 0x3F3-0x3F6 in FU, too, and free in both files.
- Stick from where the hunter looks. Light standing: 60 degrees ahead rolls, all else and no stick steps back; after a shot 45 / 135. Heavy standing: always a roll ahead; after a shot 60, beyond that a side roll.
- Windows after a shot by recoil: P3 26 small (1105), 84 middle (1101), 110 large (1108). Our numbers are the same: FU's shots start 4 frames earlier, and an action of ours starts 4 later.
- P3's actions 4:05 small, 06 middle, 07 large, 08-0A the quick ones, 0B-12 rapid fire. **To force one: write {4, action} into its standing list in memory** (0x9E526F8 heavy rows 4, 6; 0x9E528B0 light rows 3, 5; 22 bytes each).
- FU's actions of group 1: 0 small, 4 middle, 5 large, 8 rapid (`unk1D7` rounds left), 1 reload, 2 click, 3 blow. Recoil of ammunition: `D_089786B4[2 * id]` minus byte 0x1B of the gun's record. Rapid fire of a gun: `D_08979488` {record, mask}.
- **Dust of P3 is a table for each weapon**: {s16 motion, 0, float frame, s16 bone, s16 kind}, 0x9E53350 light, 0x9E53840 heavy. Bones 17, 20 are FU's 5, 8 (`MAP` in `motion.py`); kind 2 on bone 0 is `small_dust(p, 0xA, 0xB)`.
- Load a gun in a test: bag slots, `+0x686` = slot, then L + triangle and triangle (`load` in `bowgun.py`). In P3 the slot is `+0xC1A`, rounds left `+0xC10`.
- Tests: `bowgun.py <port> light|heavy`, `bowgun_sound.py` (saves `lightbow`, `heavybow`), `bowgun_hits.py` (`popo`). The light gun of the save fires Normal Lv2 rapidly: five hits for one press.
- Choices: triangle and circle keep FU's blow on the light gun; the skill for longer evasion keeps FU's numbers. P3's sounds 41, 11, 8 are FU's 0x3F, 0x41, 0x3E.
- **Crouched fire of the heavy gun** (triangle and circle; the blow is only on SELECT there). P3: 4:13 down (1:24, 156 frames), 4:15 circle loads the belt, 4:16 / 4:17 fire (1:29, 1:2c), 4:18 empty click (1:2f), 4:19 ammunition does not suit
  (click, then up), 4:1A wait (1:26), 4:14 up (1:25; from frame 32 cross rolls). Code 0x9E4FDA0, 0x9E4704C, 0x9E5033C, 0x9E50804, 0x9E501CC. Before the belt cross does nothing. Circle in frames 50-148 of the way down is kept and taken at 148.
  Fire repeats after 44 frames (large recoil 94), belt by ammunition 0x9E52528. No reloading in the crouch. Ours: actions 0x23-0x2A of group 1, belt `+0x7C6`.
- **`early`, the last number of a row "what follows", is how many frames BEFORE `from` a press counts**, not a frame: 150 and 100 mean from frame 50 (tried: 44 no, 52 yes).
- Which ammunition: P3's record of a heavy gun (0x89891DC, 80 bytes, row 83 + n) has 5 signed bytes at +0x14, numbers of ammunition (item - 0x5E there, item - 0x60 = `unk55C` here; 0-19 are the same, then the order differs). Nothing else in the
  record gives that list. Both games have Meteor Cannon, Tigrex Howl, Ukanlos Cannon (P3's list, as far as the gun loads it here), Bone Shooter, Tigrex Skull, Skull+ (load none of P3's). All others: `suits()`, OUR choice,
  the highest level of normal, pierce, pellet, and crag, clust, elements, dragon of which the gun holds more than the plain one. Tried on P3's own guns it gives another list for most: 61 kinds right, 171 too many, 67 missed.
- Aiming while the hunter stands: `func_09AA4CD0`, works only while the motion is 0x3E9 and `unk5F3` is 1, so the crouch lends it both. Poses: `func_09A8B328(p, up, down)`.
- Traps: `unk468` is counted down by the game each tick, never a counter of ours. With a gun `+0x1124` stays empty: buttons held are `+0x480` (0x2000 circle).
- Motion file 3398 is full (`THIN` 5): 1:30, 1:31, the click while aiming up or down, have no room; it uses the aim of waiting, so the hand on the trigger moves less there.
- Not seen in P3: the way out of rapid fire (only from its last round, read in the code). Not done: P3's revised aim after a large shot (1:09, 1:0a).

## Effects of Portable 3rd (`MOD_AXE_EFFECTS` in `include/mod_axe.h`)

- `mod/src/effects.c` plays P3's format (it knows nothing of the axe), `mod/src/axe_effects.c` says when: P3's frames, and `phial_of()`, **the one place that chooses
  colors and effects by phial** (by `axe_phial`; the rows 1-5 are P3's, all seen in our game, not compared yet). `uv run mod/tools/axe_effects.py` makes the data, 220 KB in our code.
- Sets in memory: table `*0x8A31E84`, 12 bytes each {u16 flags, u16 file, pointer}. Set 0x2F + number of the PLAYER is the weapon's: file **5128 for the axe, all phials**; 0x2C (file 5110) common. Banks of models and pictures {-, pmo, TMH}: 0, 1, 3, 5 = files 5103, 5104, 5106, 5108; 6 = 5127 (for the axe).
- A set {count, size, offsets}; an effect {n, offset of the emitters, n - 1 offsets of particles}, structs `Emitter`, `Kind` in effects.c. A particle is one group of a pmo with curves for alpha,
  color, group, place, turn, scale, u, v (time -1 ends, -2 loops). A color given at the start replaces that of all particles. The float before the emitters (0.3) is not used by us.
  P3's code: 0x9C0CF1C an effect's tick, 0x9C0CAC0 and 0x9C046D8 a particle starts, 0x9C024C4 its tick, 0x9C02CC4 draws it; `we08`: 0x9E4A1DC the glow.
- P3 has no glow while the hunter stands with the sword: it runs along the blade in cuts (7 ticks) and stays from the stab to the blast. Bones: P3 0, 7, 11 = FU 1, 14, 18; the hands match.
- **For the red glow of the dual blades or the long sword**: their set through axe_effects.py (`SET`; `effect_data` is one blob: give `effect_start` the set as an argument), then calls of `effect_start`.
- FU's own effects (`func_09CAEEE8`..) are functions with fixed numbers and read no sets. Drawing in FU: `draw_in_layer` (names.h), layer 7 is what is transparent, sorted by depth; the element's virtual function 0xC
  writes commands to `*D_089CC000++`. `func_0884BB58` draws the layers: elements must be in before. Leave E7, 4A, 4B at 0; the game does not set C6, C7, C9, DB, DE again. View: `D_089CBBE4->unkB80`.
- `func_09C2BF00` clears FU's effects, but NOT when only the area changes: ours compare +0x29A (area) of the hunter.
- Trap: a pmo without vertex numbers has several strips one behind the other; the address goes on by itself (`display_list` in model.py). Trap: `cond ? u32 : float` is a float, a color loses its low byte.
  Trap: psp-gcc makes `lwl` for `a = b` of a struct of floats, which the assembler refuses: copy the words.
- Compare: stop both games at each write of the frame counter (+0x90 FU, +0xF74 P3: a memory breakpoint) and take a picture: the same frame of the same motion, exact to the tick. `gpu.record.dump` gives the drawing commands.
- Cost: about 0.1-0.2 ms a tick in a discharge, 80 particles at once keep 30 pictures a second (33.4 ms). Test: `mod/tests/switch_axe_effects.py <port> moves` (`school`), `area` (`axe_quest`).
- Not done: extra sparks of the element blasts, P3's smaller blast (0.8), other weapons.

## Gathering from the floor (`MOD_GATHER_ALL` in `include/mod_gather.h`, `mod/src/gather.c`)

- A spot (24 bytes, see "Gathering spots" above): +0x12 draws left (0xFF without end; each quest has its own: a honey nest of area 92 has 6 mixed draws in one, honey without end in the bow's training quest), +0x14 kind (0 floor), +0x16 draws that are certain; then each draw can end the spot (skills change the odds). Action 0x47, or 0x5D out of a crouch.
- One draw, into the bag, with its message: `func_09AAA720(p, 0)`; other numbers carve. It picks from {u16 weight, u16 item}.. 0xFFFF, `func_08869750(D_08A62C7C, id)`; item 0 is "nothing" and takes no draw away.
- Messages: `func_08830728(ui, 1, 0, item)` got it, `(1, 3, item)` the stack is full, `(0, 0, 0)` nothing. Full bag: `+0x52F` of `D_089CBBEC` is not 0 while the game asks (cross is yes in this version). `+0x1D7` of the hunter: it is carried in both hands.
- `func_08849478(ui)` is the last thing that the screen of a quest draws: a place for more. `game.state.load {"path"}` gives a test a fresh start in the same emulator.

## Plants in the wind (`MOD_WIND` in `include/mod_wind.h`, `mod/src/wind.c`), and how an area is drawn

- The area: `D_09A4F060->unk0`, model (pmo) at +0x50, **its lists and corners as they are drawn at +0x54: a copy in the memory of the graphics chip** (0x0414E000 in Pokke; a change of the model in RAM does nothing), textures +0x70 (TMH), second model +0x1D0.
  `func_088C7914` draws the first model, once a frame, in the village and in quests. The second (what stands on the ground; copy at +0x1D4) is drawn by `func_088C7CDC` or, as single trees, by the area's own module (2, 202, 211): so `wind.c` moves both from the first hook. A group of the model has one material: byte map group -> material at the third of the 8 offsets of the header, materials at the fifth, 16 bytes each, +8 the picture.
- Pokke is area 139, all its plants are group 8 (mesh 3, 1176 corners, 330 strips), picture 14 of 42: grass, flowers (lying), branches, bark, conifers. What a strip shows is known by the middle of its u, v, not by a corner: the pictures touch.
- Steps of a corner are 1.8 units in a model as large as an area, too rough for slow movement: ours are floats (type 0x119A for 0x111A). Addresses in a list: `14` counts from the list, then 24 bits do not reach from there to our code; so absolute ones, with `10` for the upper byte.
- **What is a plant is data: `mod/wind/*.txt`**, one line for each picture (sum of its pixels), the same for all areas; `uv run mod/tools/wind.py` makes the table (before `build.sh iso`), its `sheet` command draws the pictures of an area with what is
  described, how large each part is in the world and which edge is up. **Area n is file 5808 + n** of DATA.BIN. Meshes repeat their sheet (first two floats of a mesh: factors for u, v).
- `wind.c` puts the corners (20 bytes) into the free rest of our 1 MB, up to 0x09EFC000 (the last 16 KB are for tests), and what moves (32 bytes, 5120 of them) at 0x09DD8000-0x09E00000, behind the weapon models. The fullest areas are 228 and 230: 9253 corners, 2.5 ms. A corner that also belongs to something still stays, so there are no gaps. A step of 12 in the root of a number is too few for cards of 8000 and more: the crowns flew; now `sqrt.s`.
- **Any area of any map from any quest**: `uv run mod/tests/wind.py <port> areas <folder> <area ..>` (state `axe_quest`): the first exit is pointed there, the place to arrive comes from the exits in `extracted/overlays/stage<area>.ovl` (records of 0x34 bytes, loaded at 0x9D63000).
- The farm is area 46, but its file is 6075 + 0-15 by its upgrades (`func_088C6AF8`): the landscape is the same in all 16, the upgrades are the second model: of them the big tree and a round bush sway, crops and tools stay. Closed in the save of the tests; ways of the village: table 0x9B03F78,
  20 bytes {area, flags, x, y, z, angle}, changed just after the button. `wind.py <port> farm <folder>` does that. Area 66 is the house: the village again, seen from its window, so the conifers outside sway. 85 the gathering hall, 13 probably the kitchen (its pictures).
- `wind.py <port> here <folder> <state ..>` loads states while the wind blows. **`patch` on a state of the same build takes the plants away from the wind** (our variables are empty, the lists are ours already); and a hook that a newer build no longer has
  stays in an older state and jumps into nothing: `mod/play.sh states` after each change of the hooks.
- **Trap: globals without a value went into `.sbss`, which extra.ld did not name, so they lay on the starts of the hooked functions** (`end`). extra.py names it now and refuses anything behind `end`.
- Maps: number at `*D_089CC438` + 0x6AF10, areas at `0x9CE4708` + 8 * map {count, pointer to u16} (game_sub). 0 village (139, 66 the house, 46 the farm), 1 fortress, 2 Forest and Hills, 3 Desert, 4 Swamp, 5 Volcano, 6 Jungle,
  7 Schrade, 8 battleground, 9, 10 arenas, 11 Snowy Mountains, 12 Town, 13-15 Tower, 16-21 the night of 2-6 and 11, 22 moat arena, 23 peak, 26-29 Old Jungle, Desert, Swamp, Volcano, 30, 31 Great Forest day, night.
- Which areas have wind and which have no plants: `mod/wind/README.md`. The test cannot leave 82, 90, 91, 127-130, 138 (their exits lie elsewhere): put them last.
- Plants in triangles, the most in one area: farm 442, Snowy Mountains 4193, Forest and Hills 4604, Swamp 3612, Old Swamp 4916, Jungle 3381, Desert 3404, Great Forest 4345 (Pokke 633). Day and night share most pictures. Many groups have the corner type 0x91A (numbers of 8 bits), not 0x111A.

## Sharper pictures: a texture pack of PPSSPP (nothing in the game changes; `mod/assets/README.md`)

- `mod/build.sh iso` packs `<name>.png` of two folders: `mod/assets/textures` (in git: only what we drew ourselves, and `list.txt`, the names, textures and shapes) and `mod/assets/local/textures`
  (ignored by git, wins: all that comes from pictures of the game, also through an AI). `mod/tools/assets.py [profile ..]` alone does it, too; always into `ppsspp-test` and `ppsspp-axe`.
- `mod/assets/local` is a repository of its own, `mhfu-mod-assets` (private): commit and push there after a change of its pictures; `git status` here does not show them.
- `mod/tools/textures.py` makes the local ones: `take <folder>` finds which screen each enlarged picture is, `draw` makes the sheets of letters anew. The game's own are in `build/textures/original`. PPSSPP reads the pack only when the game starts.
- The first screens are 480 x 272 in the upper left of a texture of 512 x 512, below lies old memory: `hashranges` cuts it off, or the name changes each time; the replacement then is the picture alone, 1920 x 1088.
  **Trap: the loading screen has the letters of NOW LOADING in 24 rows below its picture** (range 480 x 296); without them they are black boxes.
- To get new ones: `SaveNewTextures = True` in a profile, files in `PSP/TEXTURES/ULES01213/new`, named address, palette, data. Letters of menus: 040cc000.. (cells of 20 x 22), headings 0921fa20.., icons and frames 09156a60.. (not done).
- The test profiles have no keys for walking: for the user take the `.ini` files of `build/ppsspp-axe`.

## The camera (`MOD_FREE_CAMERA` in `include/mod_camera.h`, `mod/src/camera.c`)

- `D_089CBBE4` has six cameras of 0x1A0 bytes from +0xB0 (place +0, target +0x10); the one behind the hunter is `func_08886E50`, for bow and bowguns while they aim `func_088883C0`.
  The view (0 highest .. 4 lowest) is the byte +0x14 of the object. Rows of 0x20 bytes {.., +4 height, +8 distance, +0x10 height of the target, +0x18 least distance to the ground}: `D_08933AE0`, or
  the area's own at `*(+0xA90)` + 0x20 if its byte 2 is 0; view 0 is row 5. D-pad of this camera: +0x124 held, +0x126 pressed (0x10 up, 0x40 down, 0x20 and 0x80 sides); option up/down turned round: `*D_089CC438` + 0x6ADE1.
- Ours fills rows 1-5 with a blend and lets the game do the rest (walls, ground, smoothing). The village never runs this camera.

## Icons (`mod/src/axe_icon.c`)

- Sprites: `D_089391A8`, 0x20F of 12 bytes {u, v, w, h, texture (0x8000 | sheet), palette (11 white)}; 15 functions read it. Its sheets 0-3 are
  file 5355, in memory at 0x09187330; sheet 1 (128 x 128) is empty from y = 88 and right of x = 120, ours are at y = 72.
- No room behind the table: a new sprite lies further on in BOOT.BIN, a multiple of 12 bytes away. Ours are 0x24B3-0x24B5, in the empty recipes of
  weapons 734 and 735, **which are not free any more**. Recipes that are empty and not referred to: 862, 1004, 1146.
- Weapon: `func_0883029C(ui, item, small)` gives the number for menus (24 x 24, in lists 16 x 16), `D_0893AE68[type]` the one next to a name (12 x 16).
- P3: its sheets are in `ram.bin` at 0x9297C40, image 0 (24 x 24, Switch Axe at 144, 144) and 4 (16 x 16, at 96, 96).
- Box in the house: stand at (2100, 0, 1300), square, three times down, cross, cross. A state from before keeps the old sheet and names in memory.

## Village (lobby_task), for tests

- `mod/tests/village.py` goes by buttons from the title into the village, the house, the box, to the chief, out of the gate, into the first area, and gives a quest up.
  Loading and talks at speed 300; it waits for states, not times. A villager or a menu has the buttons while bit 2 of `D_089CC438` + 0x6B474 is set.
- The number of the quest (+0x6AF12) is there as soon as its paper is shown, also when it is declined. The first talk with the chief ends without a quest.
- House: box at (2100, 0, 1300), door (2410, 0, 1200), both square. Box, Change Equipment: 1 Change Equipment, 2 Equipment Set, 4 Reg Curr Equip. The game save owns one weapon of each type.

- Talk with cross, enter with square. The hunter is `*(0x09A4F088)` there too, villagers have the same first members.
  House door (10270, -217, 11420), smith (11293, -688, 9732), **cat that sells weapons** (11411, -590, 9903): stand at
  (11340, -690, 9985) with the angle to (11511, 9860), or the smith answers. Chief (10394, -781, 8487), gate (11000, 0, 12400).
- Equipment in the box: from `D_089CC438` + 0x548, 12 bytes each {1, kind, u16 record, ..}; worn: +0x60 and again +0x4C0. **Writing the worn weapon is not enough**: the
  village has loaded its model, and the quest keeps it. Two blades with the model of an axe stop the game: the second blade has no bones (+0x1094 is 0), which `func_09A96638` reads, then
  it jumps to a wrong address. Only a test can do that. Through the box and the equipment sets every type starts its quest, also after the axe and back: `mod/tests/item_box.py`.
- Money: `D_089CC438` + 0x696F0. The quests of the training school lend their weapon (record 464), those of the chief do not.
- The game save of the test profile (Continue) has a hunter with the Switch Axe.

## Open questions

1. Monster structure (`Unk09AC46B0`, starts like the hunter): position 0x200, angle 0x1F4, **health 0x2E4** (s16; more than the maximum is
   cut at the next hit), seen on Popo (102). State and large monsters: not looked at. Not shown to the player: the series never does that.

Add to this file what costs time to find: addresses, structure members, traps.

<!-- BACKLOG.MD GUIDELINES START -->
<!-- backlog.md-instructions-version: 1.52.0 -->
<CRITICAL_INSTRUCTION>

## Backlog.md Workflow

This project uses Backlog.md for task and project management.

**At the beginning of each conversation in this project, run `backlog instructions overview` before answering or taking action. Re-read it only if you have not read it yet in the current conversation.**

Use the overview to decide whether to search, read, create, or update Backlog tasks.

Before task lifecycle actions, read the matching detailed guide:
- `backlog instructions task-creation` before creating or splitting tasks
- `backlog instructions task-execution` before planning, changing status or assignee, adding a plan or implementation notes, or implementing task work
- `backlog instructions task-finalization` before checking acceptance criteria, writing final summaries, or moving tasks to terminal statuses

Use `backlog <command> --help` before running unfamiliar commands. Help shows options, fields, and examples.

Do not edit Backlog task, draft, document, decision, or milestone markdown files directly. Use the `backlog` CLI so metadata, relationships, and history stay consistent.

</CRITICAL_INSTRUCTION>
<!-- BACKLOG.MD GUIDELINES END -->

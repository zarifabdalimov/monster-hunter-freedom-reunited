# MHFU mod: notes for development

Goal: add new mechanics to Monster Hunter Freedom Unite (PSP, Europe, ULES01213 v1.01) in C.
Target: PPSSPP only, no real PSP or Vita. GitHub owner: `zarifabdalimov`.
This is a fork of `YggdrasziI/mhfu-decomp` (remote `upstream`), a matching decompilation of this exact release.

- `main` follows upstream without changes of ours. Our work is on `mod`; update with `git merge upstream/main`.
- `mod/`: our tools, container and `mod/README.md` (setup, commands, memory layout). Read it first.
- `include/mod.h`: one switch per change, `#define MOD_<NAME> 0|1`. All at 0 must give the original game.
- `src/`, `include/`, `config/`, `notes/`: upstream. Change them only for a mod, inside `#if MOD_<NAME>`.

## Daily commands

    mod/build.sh iso                     # compile, link what changed, write build/mhfu-mod.iso
    mod/build.sh ninja <object>          # compile one file: build/ULES01213/src/<unit>.c.o
    uv run mod/tools/ppsspp.py <port> …  # live memory, buttons, screenshots

- Docker Desktop must be running. `build/ULES01213` is the verified unmodified build: do not relink it with our
  changes (plain `mod/build.sh` does, and takes over 10 minutes per large module). Use `iso`.
- For a test: `mod/ppsspp-test.sh [iso] [state]` starts a second PPSSPP with its own profile, `build/ppsspp-test`, and
  prints its pid and port. Never touch the user's own PPSSPP process, settings or saves.
- Test faster: save states in `build/ppsspp-test/states` (`quest`: in a quest; `school`, `village`, `start`). A state
  holds the code of that moment: use one from before the module is loaded, or write the new code into memory
  (`mod/tests/drink_walk.py` does). Keys of the test profile: F2 save state, F4 load, F3 speed x10. They work only while
  its window has the focus. Teleport by writing the position; put items in the bag through memory.
- PPSSPP gives a screenshot only while the CPU is paused (`shot` does it). `cpu.resume` has no reply.

## Hard rules

- **A changed function keeps its exact size.** BOOT.BIN and the overlays call each other at fixed addresses. One
  extra instruction moves everything after it. `mod/tools/make_iso.py` refuses such a build. Compare sizes with
  `build/host-binutils/mips-ps2-decompals-size` before and after.
  Longer code must go in unused memory and be called from the original place: **not solved yet**, see below.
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
| Skills (probably) | `func_088D6A1C(o, id)`: 0xAD eat faster, 0xAE eat longer |
| `DATA.BIN` cipher | `func_0884EA1C`, `func_0884EC3C`, `func_0884ECAC`; ours in `mod/tools/mhdata.py` |

Some menus are images (language choice, title), not text.

Assets in `DATA.BIN` (6657 files): 4552 `pmo` models, 4352 `.TMH` texture files (all decode, 10036 images), 280 sounds.
Of 4238 model packages, 3912 convert with the public `mhff` parser; most of the rest are large models, probably
monsters with their mesh in a second part. Animations and skeletons: not studied.

## Done

- `MOD_DRINK_WALK`: walk while drinking and eating, no pose afterwards (the bad reaction 0x198 stays), food uses the
  animation of drinking. `unit_09AA2F78.c` has 128 free bytes (its `PAD`s). Test: `mod/tests/drink_walk.py`, about a minute.
  Not tested: multiplayer, the two skills.
- Trap in the tests: in the training quest, running on opens a message of the instructor, which stops the game until O.

## Open questions

1. Unused memory for new code: where, and how to load it (the slot of game_task is full; a new file, a PPSSPP-only area).
2. Monster structure (`Unk09AC46B0`, starts like the hunter): health, state, position. First feature proposed: show the health of the monster.

Add to this file what costs time to find: addresses, structure members, traps.
